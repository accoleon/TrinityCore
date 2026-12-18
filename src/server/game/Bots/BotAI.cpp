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

#include "BotAI.h"
#include "BotIds.h"
#include "BotPerf.h"
#include "BotOmniumFolio.h"
#include "DB2Structure.h"
#include "Vehicle.h"
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include "BotPerf.h"
#include "BotSteer.h"
#include "BotArchaeologyMgr.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "BotDungeonMgr.h"
#include "BotEncounter.h"
#include "BotOrderBoard.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotPullPlanOrders.h"
#include "BotLfgMgr.h"
#include "BotOrderEmit.h"
#include "BotPositionOrders.h"
#include "BotTankOrders.h"
#include "BotLootMgr.h"
#include "BotMgr.h"
#include "BotFightMgr.h"
#include "BotGearMgr.h"
#include "BotTravelMgr.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotSpecMgr.h"
#include "BotTalentMgr.h"
#include "CellImpl.h"
#include "Config.h"
#include "DB2Stores.h"
#include "AbstractFollower.h"
#include "ChaseMovementGenerator.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "AreaTrigger.h"
#include "Spell.h"
#include "SpellDefines.h"
#include "GridNotifiersImpl.h"
#include "Corpse.h"
#include "Group.h"
#include "Log.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "ObjectAccessor.h"
#include "CharmInfo.h"
#include "Pet.h"
#include "PetAI.h"
#include "Player.h"
#include "PathGenerator.h"
#include "Random.h"
#include "SpellHistory.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SmartEnum.h"
#include "SpellMgr.h"
#include "SmartScriptMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <atomic>
#include <climits>
#include <cstring>
#include <cmath>
#include <functional>
#include <set>
#include <limits>
#include <list>

namespace
{
    // An encounter boss whose script holds it where it stands (no combat movement, The Twin Fangs in the venom): it never
    // walks to its tank, so a tank that leaves its melee reach is out of reach until it walks back.
    bool HoldsItsGround(Creature* boss)
    {
        ScriptedAI const* const ai = boss && boss->IsAIEnabled() ? dynamic_cast<ScriptedAI const*>(boss->AI()) : nullptr;
        return ai && !ai->IsCombatMovementAllowed();
    }

    // The farthest a spot at the bot's height stands from a boss that holds its ground, as the centre distance spot
    // picks measure, and is still in the boss's own melee reach less `marginYd`: `Unit::IsWithinMeleeRange` measures in
    // three dimensions, so a boss standing below the tank's floor (a twin in the venom under the platform's edge)
    // reaches less far across it.
    float StillBossReach2d(Player const* bot, Unit const* boss, float marginYd)
    {
        float const reach = bot->GetMeleeRange(boss);
        float const dz = boss->GetPositionZ() - bot->GetPositionZ();
        return std::max(0.0f, std::sqrt(std::max(0.0f, reach * reach - dz * dz)) - marginYd);
    }

    // The shaman's Ghost Wolf.
    constexpr uint32 BOT_SPELL_GHOST_WOLF = 2645;

    // Follow directly behind the leader, like a pet/summon does. This is the
    // *centre* of the party's slot arc: a lone follower still walks exactly here.
    constexpr float BOT_FOLLOW_ANGLE = float(M_PI);

    // The arc a party's followers spread over, centred on BOT_FOLLOW_ANGLE: a
    // quarter turn each way from directly behind, so every slot stays behind the
    // leader. `MoveFollow` puts a follower at `Bot.Follow.Distance` plus both
    // combat reaches *along its own angle*, so a slot beside or in front of the
    // leader would make its bot run ahead of the person it follows to hold the
    // place - overtaking her in a corridor. Behind-only keeps every bot trailing.
    constexpr float BOT_FOLLOW_ARC_SPAN = float(M_PI) / 2.0f;
    /// The follow and melee chase gates re-test their point this often; the follow gate tests at most this
    /// many alternative points per test; a `resume` follow row is written at most this often.
    constexpr uint32 BOT_FOLLOW_GATE_TEST_MS = 500;
    // A per-bot mechanic's movement claim outlives the tick that took it by this much: it is re-taken every tick the
    // mechanic lasts and released the tick it ends, so the hold only bounds a claim whose layer stopped being ticked.
    constexpr uint32 MOVE_CLAIM_HOLD_MS = 1500;
    // The longest a bot out of combat waits on a talent change before it goes on without it.
    constexpr uint32 TALENT_HOLD_MAX_MS = 15000;
    // The pet catch-up (`UpdateAI`'s pet block): the owner distance it starts at, how long a pet that has not moved
    // BOT_PET_STALL_MOVE_YD waits, in an instance.
    constexpr float BOT_PET_CATCHUP_YD = 40.0f;
    constexpr float BOT_PET_STALL_MOVE_YD = 2.0f;
    constexpr uint32 BOT_PET_STALL_MS = 3000;
    constexpr uint32 BOT_FOLLOW_GATE_MAX_TESTS = 16;
    constexpr uint32 BOT_FOLLOW_RESUME_RELOG_MS = 3000;

    // How far a follower may sit off its own slot angle before it walks back, as
    // a fraction of the slot width. `MoveFollow`'s own tolerance is a quarter turn
    // (`ChaseAngle`'s default), which is wider than a slot in any party of three
    // or more: neighbouring followers accept each other's angles and come to rest
    // on the same point. A twentieth of a slot pins each follower to its own
    // angle - within 0.13 yd at the default distance in a four-follower party,
    // where the slot itself is 2.6 yd wide - so the middle of the arc does not
    // bunch up while the outside slots stay free to walk.
    constexpr float BOT_FOLLOW_SLOT_TOLERANCE = 0.05f;

    // The de-stack / caster-kite pass (the reference's
    // `SpacingAngleForGuid` + 2 s sweep, `MidnightBotMgr.cpp:1064,5389-5425`): the sweep's cadence,
    // the radius below which two parked bots count as "on one spot", the step to the side, and the
    // range a mob must come inside for a ranged member to back off instead of trading hits.
    constexpr uint32 BOT_SPACING_SWEEP_MS = 2000;
    // The step-aside is for bots that share no party (the auto-login pool at a camp) standing on one spot:
    // party members pick their own stop and stand points apart (`BotAI::SpotCrowded`), and the 1.2 yd this was replaced
    // the follow on ordinary overlap (about 2070 of 3396 starts in one Den soak were 0.5-1.2 yd apart).
    constexpr float BOT_SPACING_OVERLAP_YARDS = 0.4f;
    constexpr float BOT_SPACING_STEP_YARDS = 1.6f;
    constexpr float BOT_SPACING_MELEE_ON_CASTER_YARDS = 6.0f;

    // A follower only *initiates* a nav-link hop when its
    // follow anchor is at least this far away, so a member standing next to the
    // puller never asks the pathfinder at all. The mouth gate in
    // `BotDungeonMgr::TryNavLinkCross` does the rest.
    constexpr float BOT_NAV_HOP_MIN_ANCHOR_YARDS = 15.0f;

    // The deterministic side a bot steps to when it yields an overlap (the reference's
    // `SpacingAngleForGuid`): a golden-angle spread over the guid, so two bots never pick the same
    // direction and the choice is stable across logins. `[0, 2pi)`.
    float SpacingAngleForGuid(ObjectGuid guid)
    {
        constexpr float goldenAngle = 2.39996323f;   // pi * (3 - sqrt(5))
        float const angle = std::fmod(float(guid.GetCounter()) * goldenAngle, float(2.0 * M_PI));
        return angle < 0.0f ? angle + float(2.0 * M_PI) : angle;
    }

    // How long a bot stays dead before it is resurrected. Short, because a bot
    // has nobody to run back to its corpse; it simply comes back and resumes.
    constexpr uint32 BOT_CORPSE_RECOVERY_DELAY_MS = 4000;

    // Voidspark's `dead:reclaim_offset_from_camp`: a bot
    // that comes back at full health *inside* the pack that just killed it is
    // re-aggroed on the tick it stands up and dies again at the same spot. A *live hostile* this close to the corpse moves the
    // revive point `Bot.Dungeon.WipeReviveOffsetYards` further along the
    // corpse-to-threat line, so the bot stands up outside the camp instead of in
    // it. A dead or pacified creature is not a reason to move.
    constexpr float BOT_WIPE_REVIVE_THREAT_YARDS = 20.0f;
    constexpr float BOT_WIPE_REVIVE_OFFSET_YARDS = 30.0f;

    // A bot that already died at its current step without progress is revived at the closest graveyard
    // (the spirit-healer revive a player takes) instead of beside its corpse: a corpse in a pit full of packs (the
    // Gol'Bolar Quarry Mine, indoors, no mount) otherwise stands back up in the same pit three times and the step stops
    // with step_kills_bot. A graveyard this close to the corpse buys nothing over the offset revive.
    constexpr uint32 BOT_GRAVEYARD_REVIVE_AFTER_DEATHS = 1;
    constexpr float BOT_GRAVEYARD_REVIVE_MIN_YARDS = 40.0f;

    // A revive point in the open world stands this far outside every hostile creature's aggro radius
    // (`Creature::GetAttackDistance`, at most BOT_REVIVE_MAX_AGGRO_YD); when no point within the offset is clear the
    // search reaches out to two and three times the offset.
    constexpr float BOT_REVIVE_AGGRO_MARGIN_YD = 5.0f;
    constexpr float BOT_REVIVE_MAX_AGGRO_YD = 45.0f;

    // The server-wide dungeon death rule
    // (`Death.DungeonReviveAtEntrance`), with the reference's own *timing*
    // (`State_Dead`): death sticks for a while, then the player stands at the
    // dungeon's entrance. `kPreReleaseStallMs` is how long a corpse with no group
    // resurrection in sight holds; `kGroupRezWaitMs` is the same wait when a
    // resurrection is *actually possible* - the capability test
    // (`BotAI::ResolveRezWait`: an alive group member that carries a resurrection
    // spell at all within `Bot.CorpseRecovery.RezReachYards` of the corpse, not the
    // reference's alive-healer-class list) - and the release jitter is the
    // reference's own ("instant release was a robot tell"), 3 s plus a
    // deterministic per-bot slice of 4 s.
    constexpr uint32 BOT_DUNGEON_DEATH_STALL_MS = 20000;
    constexpr uint32 BOT_DUNGEON_DEATH_GROUP_REZ_WAIT_MS = 90000;
    // How far the carrier may stand from the corpse for the wait
    // above to mean anything. Past it the carrier cannot reach the corpse - it is
    // outside the party's own area of the instance,
    // it fell through the world, or it is parked at the entrance of a dungeon whose
    // corpse died in the far wing - and the corpse releases instead of waiting. A
    // *bare* distance to a carrier that can walk over is explicitly not a release
    // condition, which is why this is a bound on the whole instance's scale rather
    // than the assistant's own cast range (`Bot.Resurrect.Range`).
    constexpr float BOT_CORPSE_REZ_REACH_YARDS = 150.0f;
    constexpr uint32 BOT_DUNGEON_DEATH_JITTER_MIN_MS = 3000;
    constexpr uint32 BOT_DUNGEON_DEATH_JITTER_SPAN_MS = 4000;

    // How far from the party's anchor the assist may still hold
    // an enemy. A mob that flees past this is dropped instead of followed, so an
    // in-instance follower can never be dragged out of the party by a runner.
    constexpr float BOT_ASSIST_LEASH = 40.0f;

    // In a dungeon or raid, the farthest a party member may stand from the bot and still anchor the assist leash.
    // A member that released and walks back from the instance entrance is hundreds of yards from the fight: an
    // enemy it pulls there is that member's fight, not one the bot leaves its own fight (a boss) to chase.
    constexpr float BOT_ASSIST_INSTANCE_MEMBER_SPAN = 100.0f;

    // The share of the *human* anchor's threat on an
    // enemy a follower may reach before it stops swinging. `mod-playerbots` holds
    // its dps at 80% of the best tank's threat on the current target and at 50%
    // in the AoE case (`ThreatStrategy.cpp:20-33`, fed by the 0-100 gauge
    // `ThreatValues.cpp:47-88` computes against that tank), and it needs a human
    // master present at all (`WaitForAttackStrategy.cpp:29-52`); both numbers are
    // kept here because both are the reference's own.
    constexpr float BOT_ASSIST_THREAT_CEILING = 0.80f;
    constexpr float BOT_ASSIST_THREAT_CEILING_AOE = 0.50f;

    // ... and the reference's `wait for attack` window (its
    // `WaitForAttackTimeValue` default of 10 s is a raid's pull, ours is a
    // levelling dungeon's): after this follower picks its enemy up it gives the
    // human this long to produce any threat on it before it engages anyway. The
    // window only ever runs while the human has *no* threat on the target, so in
    // a live fight - where the tank's first swing lands in a GCD - it expires
    // unused.
    constexpr uint32 BOT_ASSIST_WAIT_FOR_ATTACK_MS = 3000;

    // How far from the enemy a bot that fights from range
    // stands. Out of every melee reach and of the front-arc mechanics the hazard
    // detector's own margin covers, and inside the 30-40 yd the rotation's ranged
    // abilities cast at. A preference, not a mechanic, so it is configurable.
    constexpr float BOT_COMBAT_RANGED_DISTANCE = 25.0f;

    // ... and the inner edge of that stand-off, as a share of the distance. The
    // band - not the distance alone - is what holds it: `ChaseRange` with a
    // minimum walks the bot back out while it is inside it, so a mob that jumps
    // the mage is kept at arm's length instead of being hugged into melee range.
    constexpr float BOT_COMBAT_BAND_MIN = 0.8f;

    /// Whether a ranged or healer stand keeps the band round \a unit in a boss encounter: an encounter boss does (the band
    /// keeps them out of what strikes round it); an add of the encounter is dealt with from anywhere in casting reach, as
    /// players do, and a walk out to a band round it would cancel the casts at it.
    bool KeepsCombatBand(Unit const* unit)
    {
        Creature const* const creature = unit ? unit->ToCreature() : nullptr;
        if (!creature)
            return false;
        if (creature->IsDungeonBoss() || creature->isWorldBoss())
            return true;
        InstanceScript const* const instance = creature->GetInstanceScript();
        return instance && instance->GetBossDungeonEncounter(creature);
    }
    // A dead bot sent to its dungeon's entrance stands up once it is this near the entrance (its teleport has landed).
    constexpr float BOT_DUNGEON_ENTRANCE_LANDED_YD = 5.0f;

    // How long a victim stays out of the bot's sight while the bot stands (moves less than the yards below) before the
    // bot leaves it for a fight enemy it sees, and how long it then leaves it alone.
    constexpr uint32 BOT_SIGHT_BLOCKED_MS = 4000;
    constexpr float BOT_SIGHT_BLOCKED_MOVE_YD = 2.0f;
    constexpr uint32 BOT_SIGHT_BLOCKED_FORGET_MS = 30000;
    // A walking add the stand found no spot for is left this long (`BotAI::UpdateStandSpot`); it walks on meanwhile.
    constexpr uint32 BOT_STAND_GIVEN_BACK_MS = 10000;

    // How often the fight's posture re-states itself while it lasts. The line is
    // the evidence for "where does each role stand" (a movement generator's state
    // cannot be read from outside a running server), so a lasting posture keeps
    // naming itself with the fresh distance and threat - the same throttle the
    // threat hold uses below.
    constexpr uint32 BOT_COMBAT_POSTURE_RELOG_MS = 10000;

    // The posture line also re-states itself when the geometry it reports changes (a
    // melee bot crossing the target's flank, a tank's count of attackers behind it), but never
    // more often than this.
    constexpr uint32 BOT_COMBAT_POSTURE_GEOMETRY_RELOG_MS = 1000;

    // A melee damage dealer's spot behind a target that is busy with someone else:
    // `ChaseAngle` is relative to the target's facing, so pi is its back, and the tolerance is the
    // quarter turn the ranged band's bearing uses as well.
    constexpr float BOT_MELEE_BEHIND_TOLERANCE = float(M_PI_4);

    // How often a tank may step back to bring the attackers behind it into its front arc
    // (NPCBots `AdjustTankingPosition`), drawn per step from this interval.
    constexpr uint32 BOT_TANK_STEP_MIN_MS = 2000;
    constexpr uint32 BOT_TANK_STEP_MAX_MS = 4000;

    // ... and how often a ranged stand-off that the enemy has walked *inside* is
    // re-issued. The band is a chase range, and a chase generator owns the movement
    // slot until something replaces it - it does not re-read its range when the
    // enemy closes, so a band only ever issued while no chase is active can never
    // be re-established (the live "healer in melee": `fights 'Vicious Thug' from
    // range (24.0-30.0 yd): 0.5 yd`). Re-issuing is throttled rather than per tick
    // so the bot is not replanning its way out while it is already walking.
    constexpr uint32 BOT_COMBAT_BAND_RETRY_MS = 1000;

    // How close a ranged damage dealer stands to a target behind a targeting-interference cloud
    // (`BotAI::UpdateInterferenceClose`): a cloud is centred on the unit that carries it, so a few
    // yards off that unit's combat reach is inside it.
    constexpr float BOT_INTERFERENCE_CLOSE_YARDS = 3.0f;

    // The party healer's tank-anchored spot (`BotAI::UpdateHealerSpot`). The spot is re-picked when
    // the anchor walked more than this far from where it stood at the pick (a tank holding a mob still
    // shuffles a yard or two; a tank that drags the pack to a new corner is a new fight geometry) ...
    constexpr float BOT_HEALER_SPOT_ANCHOR_MOVE_YARDS = 6.0f;
    // ... never more often than this, and never while a cast or channel is in progress.
    constexpr uint32 BOT_HEALER_SPOT_REPICK_MS = 1000;
    // The healer is "at" its spot within this distance (the point move's own arrival slack and a tank's push).
    constexpr float BOT_HEALER_SPOT_ARRIVED_YARDS = 2.0f;
    // Candidate bearings per ring, and how many of the best-scored candidates get a real path (the
    // `PathGenerator` call is the expensive part of a pick).
    constexpr uint32 BOT_HEALER_SPOT_BEARINGS = 16;
    // How far a ring candidate may lie off its ring and a path candidate off its path point (random, drawn
    // once per pick).
    constexpr float BOT_SPOT_RING_JITTER_YD = 0.75f;
    constexpr float BOT_SPOT_PATH_JITTER_YD = 0.75f;
    constexpr uint32 BOT_HEALER_SPOT_PATHS = 8;
    // A mob "in melee of the healer" for the re-pick and the score: its reach plus this margin.
    constexpr float BOT_HEALER_SPOT_MELEE_MARGIN = 3.0f;

    // How often an in-instance damage dealer in combat re-tests its line of sight to the party
    // healer, the tank and its victim (`BotAI::TrackPartySight`); a `Combat.spacing.party_sight` row is
    // written on a change only.
    constexpr uint32 BOT_PARTY_SIGHT_MS = 500;

    // An in-instance ranged damage dealer or party healer in a group stands where it is while it sees
    // and reaches the units it has to (`BotAI::UpdateStandSpot`). Its stand is tested this often ...
    constexpr uint32 BOT_STAND_TEST_MS = 500;
    // ... a miss has to last this long before the bot moves (a mob running in, a member stepping past a pillar) ...
    constexpr uint32 BOT_STAND_MISS_GRACE_MS = 1500;
    // ... a pick that found no point waits this long before the next one ...
    constexpr uint32 BOT_STAND_NONE_RETRY_MS = 3000;
    // A raid healer's stand counts this many of the most hurt members (`BotAI::UpdateStandSpot`).
    constexpr size_t BOT_RAID_STAND_SOFT_NEEDS = 5;
    // ... the healer's "members it heals" are the members below this health ...
    constexpr float BOT_STAND_HURT_PCT = 90.0f;
    // ... a point is rejected within a resting creature's aggro radius (`Creature::GetAttackDistance`) plus this ...
    constexpr float BOT_STAND_RESTING_MARGIN_YARDS = 5.0f;
    // ... the resting creatures are searched this far around the bot (the far ring plus the widest aggro radius) ...
    constexpr float BOT_STAND_RESTING_SEARCH_YARDS = 90.0f;
    // ... and the points of a path are sampled this far apart.
    constexpr float BOT_STAND_PATH_STEP_YARDS = 2.0f;
    // How far from a rooted party member its prison (a hostile summon of the member) is looked for.
    constexpr float BOT_MEMBER_PRISON_SEARCH_YARDS = 8.0f;

    // A melee damage dealer re-picks its angle only after a miss lasting `BOT_STAND_MISS_GRACE_MS`, and a
    // pick that found no angle seeing the healer is not re-run for this long.
    constexpr uint32 BOT_MELEE_SPOT_NONE_RETRY_MS = 5000;

    /// The shared two-way eye-height sight test (`BotSteer::EyesMeetAt` / `BotSteer::EyesMeet`).
    bool BotEyesMeetAt(Map const* map, PhaseShift const& phase, float x, float y, float ez, float ux, float uy, float uz)
    {
        return BotSteer::EyesMeetAt(map, phase, x, y, ez, ux, uy, uz);
    }

    bool BotEyesMeet(Map const* map, PhaseShift const& phase, float x, float y, float ez, Unit const* unit)
    {
        return BotSteer::EyesMeet(map, phase, x, y, ez, unit);
    }

    // A melee damage dealer's spots around its victim, relative to the victim's facing, in order: behind
    // (out of its frontal cleave), then 45 degrees off it either side, then the flanks. None is inside the 120-degree front
    // arc; the side spots hold a tighter tolerance so the chase never drifts into it.
    constexpr float BOT_DPS_MELEE_SIDE_TOLERANCE = float(M_PI) / 8.0f;
    /// How long a melee damage dealer leaves a target with no dry spot in reach once it took another that stands dry.
    constexpr uint32 BOT_MELEE_DRY_GIVE_BACK_MS = 5000;

    /// The spot machinery the party healer's spot (`BotAI::PickHealerSpot`) and a damage dealer's spot
    /// (`BotAI::UpdateStandSpot`, `BotAI::PickMeleeDpsAngle`) share: the two-way eye-height sight test, the
    /// teleport-trigger exclusion, ground points on a ring, and the real-path pick of the best candidates.
    class BotSpotPicker
    {
    public:
        explicit BotSpotPicker(Player* bot)
            : _bot(bot), _map(bot->GetMap()), _phase(bot->GetPhaseShift()), _eye(bot->GetCollisionHeight()) { }

        /// The bot standing at (x, y, z) and \a unit see each other (`BotEyesMeet`), and, for a player, the spell's own
        /// sight test between them holds too.
        bool Sees(Unit const* unit, float x, float y, float z) const
        {
            return BotEyesMeet(_map, _phase, x, y, BotSteer::EyeZ(_map, _phase, x, y, z, _eye), unit) && SpellSees(unit, x, y, z);
        }

        /// The line a spell between the bot standing at (x, y, z) and the player \a unit tests (`Spell::IsWithinLOS`
        /// with the target as the source: `WorldObject::IsWithinLOSInMap` from the player's feet plus its collision
        /// height to the bot's feet plus the same height). The eye test above lowers an eye under a ceiling, so a
        /// player standing under or inside a model passes it while every heal on that player is refused for line of
        /// sight. A creature passes (its spells test its hit sphere, as the eye test does).
        bool SpellSees(Unit const* unit, float x, float y, float z) const
        {
            if (unit->GetTypeId() != TYPEID_PLAYER)
                return true;
            // Both ways: the bot's spell on the player tests the line from the player, the player's (a healer's) spell on
            // the bot the line from the bot.
            float const h = unit->GetCollisionHeight();
            float const ux = unit->GetPositionX(), uy = unit->GetPositionY(), uz = unit->GetPositionZ();
            return _map->isInLineOfSight(_phase, ux, uy, uz + h, x, y, z + h, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2)
                && _map->isInLineOfSight(_phase, x, y, z + _eye, ux, uy, uz + _eye, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2);
        }

        /// The bot standing at (x, y, z) and a unit with eye height \a eye standing at \a at see each other.
        bool SeesPoint(Position const& at, float eye, float x, float y, float z) const
        {
            return BotEyesMeetAt(_map, _phase, x, y, BotSteer::EyeZ(_map, _phase, x, y, z, _eye), at.GetPositionX(), at.GetPositionY(),
                BotSteer::EyeZ(_map, _phase, at.GetPositionX(), at.GetPositionY(), at.GetPositionZ(), eye));
        }

        /// A teleport trigger (an `areatrigger_teleport` row: Shadowfang Keep's 2408 below the entrance is an
        /// instance exit) is never a spot nor a point the walk crosses.
        bool InTeleportTrigger(float x, float y, float z)
        {
            _found.clear();
            sBotMgr->FindAreaTriggersAt(_bot, _bot->GetMapId(), x, y, z, _found);
            for (AreaTriggerEntry const* at : _found)
                if (sObjectMgr->GetAreaTrigger(at->ID))
                    return true;
            return false;
        }

        /// The ground at \a radius yards on bearing \a angle from (cx, cy), searched from \a cz + 4 down 10 yd.
        bool Ground(float cx, float cy, float cz, float radius, float angle, float& x, float& y, float& z) const
        {
            x = cx + radius * std::cos(angle);
            y = cy + radius * std::sin(angle);
            z = _map->GetHeight(_phase, x, y, cz + 4.0f, true, 10.0f);
            return std::isfinite(z) && z > INVALID_HEIGHT;
        }

        /// A melee spot \a radius yards on bearing \a angle from \a target: the ground on the target's floor (within 3 yd of its
        /// feet, searched as `Ground` does), else a floor above it from which the bot standing there still reaches the target in
        /// three dimensions (`Unit::IsWithinMeleeRangeAt`, less half a yard): a boss standing in a pit or pool below the floor
        /// its melee stand on (The Twin Fangs in the venom, 3.9 yd under the platform, combat reach 28).
        bool MeleeGround(Unit const* target, float radius, float angle, float& x, float& y, float& z) const
        {
            float const tz = target->GetPositionZ();
            if (Ground(target->GetPositionX(), target->GetPositionY(), tz, radius, angle, x, y, z) && std::fabs(z - tz) <= 3.0f)
                return true;
            float const reach = _bot->GetMeleeRange(target) - 0.5f;
            float const rise = reach * reach - radius * radius;
            if (rise <= 9.0f)
                return false;
            float const top = std::sqrt(rise);
            x = target->GetPositionX() + radius * std::cos(angle);
            y = target->GetPositionY() + radius * std::sin(angle);
            z = _map->GetHeight(_phase, x, y, tz + top, true, top - 3.0f);
            return std::isfinite(z) && z > tz + 3.0f && z <= tz + top && target->GetExactDist(x, y, z) <= reach;
        }

        /// Sorts \a candidates by \a better, gives the best \a maxPaths a real path (reachable on the navmesh, ending
        /// at the point, bounded in length, not crossing a teleport trigger; the spot the bot stands on needs none),
        /// moves each pathed candidate to its path's end with its walk, and sorts the survivors into \a pathed.
        /// A candidate type has X, Y, Z, Straight, Walk and Current. \a tried counts the paths calculated.
        template<class C, class Better>
        void Pick(std::vector<C>& candidates, std::vector<C>& pathed, Better better, uint32 maxPaths, uint32& tried)
        {
            std::sort(candidates.begin(), candidates.end(), better);
            tried = 0;
            for (C& c : candidates)
            {
                if (c.Current)
                {
                    pathed.push_back(c);
                    continue;
                }
                if (tried >= maxPaths)
                    continue;
                ++tried;
                PathGenerator path(_bot);
                if (!path.CalculatePath(c.X, c.Y, c.Z, false)
                    || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)))
                    continue;
                Movement::PointsArray const& points = path.GetPath();
                if (points.empty())
                    continue;
                G3D::Vector3 const end = points.back();
                if (std::hypot(end.x - c.X, end.y - c.Y) > 2.0f || std::fabs(end.z - c.Z) > 3.0f)
                    continue;
                float const walk = path.GetPathLength();
                if (walk > c.Straight * 1.8f + 10.0f)
                    continue;
                bool crosses = false;
                for (size_t i = 1; i < points.size() && !crosses; ++i)
                {
                    G3D::Vector3 const from = points[i - 1];
                    G3D::Vector3 const to = points[i];
                    uint32 const steps = std::max<uint32>(1, uint32(std::ceil((to - from).length() / 2.0f)));
                    for (uint32 step = 1; step <= steps && !crosses; ++step)
                    {
                        G3D::Vector3 const p = from + (to - from) * (float(step) / float(steps));
                        crosses = InTeleportTrigger(p.x, p.y, p.z) || (StepBlocked && StepBlocked(p.x, p.y, p.z));
                    }
                }
                if (crosses)
                    continue;
                c.X = end.x;
                c.Y = end.y;
                c.Z = end.z;
                c.Walk = walk;
                pathed.push_back(c);
            }
            std::sort(pathed.begin(), pathed.end(), better);
        }

        /// A point of a candidate's walk that drops the candidate (unset: none), tested with the teleport
        /// triggers every 2 yd along the path.
        std::function<bool(float, float, float)> StepBlocked;

    private:
        Player* _bot;
        Map* _map;
        PhaseShift const& _phase;
        float _eye;
        std::vector<AreaTriggerEntry const*> _found;
    };

    // ... and how often a *held* swing says so again. The hold is deliberate - a
    // dps rides the tank's threat line and stops swinging - but the rotation has
    // no "nothing castable, so auto-attack" fallback, so a held bot with every
    // step on cooldown really does nothing at all: the live report is "once it's
    // on cooldown, it just stands still and not auto-attack". A transition line
    // alone leaves a pause of minutes unexplained, so a hold re-states itself
    // (with the fresh numbers) once per this interval.
    constexpr uint32 BOT_ASSIST_HOLD_RELOG_MS = 10000;

    /// A following bot standing farther than `Bot.Follow.Distance` plus this from its anchor, out of combat,
    /// re-issues its follow (at most every `BOT_FOLLOW_REPATH_MS`): the follow generator paths again only when its
    /// target moves, and the dungeon walk's party hold keeps the anchor still until that follower has closed up.
    constexpr float BOT_FOLLOW_REPATH_SLACK_YARDS = 6.0f;
    constexpr uint32 BOT_FOLLOW_REPATH_MS = 2000;
    /// After this many re-issued follows without the bot moving, it walks to the anchor's own position
    /// (BotSteer::MoveTo, "follow_unstick") and then follows again.
    constexpr uint32 BOT_FOLLOW_UNSTICK_NUDGES = 2;
    constexpr uint32 BOT_FOLLOW_UNSTICK_MS = 8000;
    /// A step-aside point is on the navmesh when a polygon lies this close in 2D and in z.
    constexpr float BOT_SPACING_MESH_2D_YD = 0.5f;
    constexpr float BOT_SPACING_MESH_Z_YD = 1.5f;

    using BotIds::IsRealPlayer;

    // The engage stand-off of a ranged posture. A spell whose
    // reach is melee's is not a ranged spell, one beyond 45 yd is a utility
    // outlier (a pull or a mark), and the bot stands this far inside the
    // longest one that remains so a step of the mob does not take it out of range.
    constexpr float BOT_ENGAGE_MIN_SPELL_RANGE = 5.0f;
    constexpr float BOT_ENGAGE_MAX_SPELL_RANGE = 45.0f;
    constexpr float BOT_ENGAGE_RANGE_MARGIN = 2.5f;

    /// Whether \a bot holds no real specialization yet: the `Initial` pseudo-spec
    /// every class holds below level 10 (or none at all).
    bool HoldsInitialSpecialization(Player const* bot)
    {
        ChrSpecializationEntry const* const spec = sChrSpecializationStore.LookupEntry(uint32(bot->GetPrimarySpecialization()));
        return !spec || spec->OrderIndex >= INITIAL_SPECIALIZATION_INDEX;
    }

    /// The posture of a class before it has a specialization.
    /// Every specialization of a Mage, Warlock, Priest and Evoker casts, and two of
    /// a Hunter's three shoot (`SpecFightsInMelee` below); every other class has a
    /// melee specialization and keeps the pre-795 close-in.
    bool InitialClassFightsAtRange(uint8 charClass)
    {
        switch (charClass)
        {
            case CLASS_MAGE:
            case CLASS_WARLOCK:
            case CLASS_PRIEST:
            case CLASS_EVOKER:
            case CLASS_HUNTER:
                return true;
            default:
                return false;
        }
    }

    /// Whether a specialization fights in melee. The client
    /// data cannot answer it: `ChrSpecialization` carries the *role*
    /// (tank/healer/damage) and no attack type at all (`DB2Structure.h:922-945`),
    /// and neither does the Single Button Assistant list the rotation is compiled
    /// from (`AssistedCombat*`). This is the same class+tab approximation the
    /// reference makes (`mod-playerbots`, `PlayerbotAI::IsRanged`,
    /// `src/Bot/PlayerbotAI.cpp:1918-1953`), keyed on the `OrderIndex` each
    /// specialization has in the client's own `ChrSpecialization.db2` - the
    /// class's tab order, so paladin 0/1/2 = Holy/Protection/Retribution and
    /// druid 0..3 = Balance/Feral/Guardian/Restoration.
    bool SpecFightsInMelee(uint8 charClass, int8 orderIndex)
    {
        switch (charClass)
        {
            case CLASS_WARRIOR:       // Arms 0, Fury 1, Protection 2
            case CLASS_ROGUE:         // Assassination 0, Outlaw 1, Subtlety 2
            case CLASS_DEATH_KNIGHT:  // Blood 0, Frost 1, Unholy 2
            case CLASS_DEMON_HUNTER:  // Havoc 0, Vengeance 1, Devourer 2
                return true;
            case CLASS_PALADIN:       // Protection 1, Retribution 2 (Holy 0 casts)
                return orderIndex != 0;
            case CLASS_SHAMAN:        // Enhancement 1 (Elemental 0 and Restoration 2 cast)
                return orderIndex == 1;
            case CLASS_MONK:          // Brewmaster 0, Windwalker 2 (Mistweaver 1 casts)
                return orderIndex != 1;
            case CLASS_DRUID:         // Feral 1, Guardian 2 (Balance 0 and Restoration 3 cast)
                return orderIndex == 1 || orderIndex == 2;
            case CLASS_HUNTER:        // Survival 2 (Beast Mastery 0, Marksmanship 1 shoot)
                return orderIndex == 2;
            default:                  // Priest, Mage, Warlock, Evoker
                return false;
        }
    }

    /// One follower's place in the party's chase arc: its index among the online
    /// members of its group other than the anchor, how many followers share the
    /// arc, and the chase angle and tolerance that follow from them. The group's
    /// member list is one list in one order for every member - the order
    /// `mod-playerbots`' `Formation::GetFollowAngle` indexes its roster by - so
    /// the slots of a party are distinct however many bots ask for one.
    ///
    /// This is the *travel* formation. A follower that is
    /// fighting holds the posture its role gives it instead
    /// (`BotAI::UpdateCombatPosture`), and the arc deliberately stays behind-only
    /// there too: nothing a fight needs is in front of the anchor, while a slot in
    /// front of her is exactly what makes a bot overtake the human in a corridor.
    struct FollowSlot
    {
        uint32 Index = 0;                // this follower's place in the arc
        uint32 Followers = 1;            // how many followers share it
        float Angle = BOT_FOLLOW_ANGLE;  // 0 = in front of the anchor, M_PI = behind
        float Tolerance = float(M_PI_4); // ... which is `ChaseAngle`'s own default
    };

    FollowSlot ResolveFollowSlot(Player* me, Unit const* anchor)
    {
        FollowSlot slot;

        Group* const group = me->GetGroup();
        if (!group)
            return slot;

        uint32 followers = 0, index = 0;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member == anchor)
                continue;

            if (member == me)
                index = followers;

            ++followers;
        }

        // `me` is online and grouped, so it is always counted; a count of zero is
        // the impossible case, and a count of one is what a lone follower already
        // was: the single point directly behind the leader.
        slot.Followers = followers ? followers : 1;
        slot.Index = followers ? index : 0;

        if (slot.Followers > 1)
        {
            float const slotWidth = BOT_FOLLOW_ARC_SPAN / float(slot.Followers - 1);
            slot.Angle = BOT_FOLLOW_ANGLE
                + (float(slot.Index) - 0.5f * float(slot.Followers - 1)) * slotWidth;
            slot.Tolerance = slotWidth * BOT_FOLLOW_SLOT_TOLERANCE;
        }

        return slot;
    }
}

namespace
{
    // `Bot.AI.SlowLayerIntervalMs`: read on the world thread, read by every map thread.
    constexpr uint32 BOT_SLOW_LAYER_INTERVAL_DEFAULT_MS = 100;
    constexpr uint32 BOT_SLOW_LAYER_INTERVAL_MAX_MS = 1000;
    std::atomic<uint32> s_slowLayerIntervalMs{ BOT_SLOW_LAYER_INTERVAL_DEFAULT_MS };
}

void BotAI::ReloadTickConfig()
{
    int32 const ms = sConfigMgr->GetIntDefault("Bot.AI.SlowLayerIntervalMs", int32(BOT_SLOW_LAYER_INTERVAL_DEFAULT_MS), true);
    s_slowLayerIntervalMs.store(uint32(std::clamp<int32>(ms, 0, int32(BOT_SLOW_LAYER_INTERVAL_MAX_MS))), std::memory_order_relaxed);
}

uint32 BotAI::SlowLayerIntervalMs()
{
    return s_slowLayerIntervalMs.load(std::memory_order_relaxed);
}

bool BotAI::AdvanceSlowLayers(uint32 diff)
{
    uint32 const interval = SlowLayerIntervalMs();
    if (!interval)
        return true;
    if (!_slowLayerPhased)
    {
        // The first tick runs every layer; the bot's phase inside the interval comes from its guid.
        _slowLayerPhased = true;
        _slowLayerElapsedMs = uint32((me->GetGUID().GetCounter() * UI64LIT(2654435761)) % interval);
        return true;
    }
    _slowLayerElapsedMs += diff;
    if (_slowLayerElapsedMs < interval)
        return false;
    // A long map update is one due tick, and the phase is kept.
    _slowLayerElapsedMs %= interval;
    return true;
}

bool BotAI::EngagedThisTick(uint32 now) const
{
    return me->IsInCombat() || (_moveOwner != MoveOwner::None && int32(_moveOwnerUntilMs - now) > 0)
        || !_assistTarget.IsEmpty() || _questAssistStartMs;
}

BotAI::BotAI(Player* player) : PlayerAI(player), _rotationState(std::make_unique<BotRotationState>()),
    _travelState(std::make_unique<BotTravelState>()), _gearState(std::make_unique<BotGearState>()),
    _specState(std::make_unique<BotSpecState>())
{
}

BotAI::~BotAI()
{
    // An AI replaced while a facing hold is up must not leave the player's facing frozen.
    if ((_faceHold.Active || _combatFacing.Focusing) && me)
        me->ClearUnitState(UNIT_STATE_FOCUSING);
}

void BotAI::UpdateAI(uint32 diff)
{
    // Declared before the facing tail so the whole tick, the tail included, is inside it.
    BotPerf::Scope const perfTick(BotPerf::Id::AIUpdate);
    // The combat facing controller runs last, on every return path below, so the facing
    // it sets is the one `Player::Update`'s `DoMeleeAttackIfReady` reads right after this tick.
    struct CombatFacingTail
    {
        BotAI* Ai;
        ~CombatFacingTail()
        {
            BotPerf::Scope const perfFacing(BotPerf::Id::AICombatFacing);
            Ai->UpdateCombatFacing();
        }
    } const combatFacingTail{ this };
    BotPerf::Scope perfPrelude(BotPerf::Id::AIPrelude);
    // The facing hold of a cast in progress, first: it re-faces the target before any
    // layer reads the bot's facing and releases a hold whose cast is gone (the bot left the world).
    UpdateFaceHold();
    if (_knockback.Active && me->IsInWorld()
        && getMSTime() >= (_knockback.Landed ? _knockback.DueMs : _knockback.LandMs))
    {
        char const* const phase = _knockback.Landed ? "after_2s" : "landing";
        if (_knockback.Landed)
            _knockback.Active = false;
        _knockback.Landed = true;
        float const floorZ = me->GetMap()->GetHeight(me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 2.0f);
        uint32 const motion = uint32(me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE));
        double const distDest = std::hypot(me->GetPositionX() - _knockback.X, me->GetPositionY() - _knockback.Y);
        BotEvent("Combat", "knockback", "landed").Bot(me).Str("phase", phase)
            .Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Real("z", me->GetPositionZ()).Real("floor_z", floorZ)
            .Real("dest_dist", distDest).Bool("in_combat", me->IsInCombat()).UInt("motion", motion).Bool("spline", me->IsSplineEnabled()).Emit();
        TC_LOG_INFO("bots", "Bot '{}' knockback_landed {} at ({:.2f}, {:.2f}, {:.2f}) floor {:.2f} dest_dist {:.2f} in_combat {} motion {} spline {}",
            me->GetName(), phase, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), floorZ, distDest, me->IsInCombat(), motion, me->IsSplineEnabled());
    }
    if (!me->IsInWorld())
    {
        StopFollow();
        return;
    }
    // The combat layers run every tick; the non-combat ones (spec and talents, upkeep, gear, goal reads, the quest
    // controller, the run exit outside an instance, archaeology, the Leveling follow, the pet upkeep out of a fight)
    // when the bot's slow interval is due, or every tick while a conditional one is engaged (`EngagedThisTick`).
    bool const slowDue = AdvanceSlowLayers(diff);
    _specLayerClock.Add(diff);
    _gearLayerClock.Add(diff);
    _questLayerClock.Add(diff);
    _dungeonExitLayerClock.Add(diff);
    _archaeologyLayerClock.Add(diff);
    // The Combat events' combat edges and the death edge, before any layer acts.
    TrackCombat(getMSTime());
    // An in-instance damage dealer's line of sight to the party healer, tank and victim.
    TrackPartySight(getMSTime());
    // A creature the bot opened on that never engaged and that it can neither see nor reach is let go.
    DropUnreachableUnengaged(getMSTime());
    // A victim behind a wall the bot stands at is left for an enemy it sees.
    DropSightBlockedVictim(getMSTime());
    // The fight walk under way: its start, its distance and its end row.
    UpdateFightWalk(getMSTime());
    // A damage dealer's spot belongs to one fight; the next one starts with a new pick.
    if (_dpsSpot.Has && !me->IsInCombat())
        _dpsSpot = DpsSpot();
    // So does the stand's walk and miss.
    if ((_stand.Move || _stand.MissSinceMs) && !me->IsInCombat())
        _stand = StandSpot();
    // The per-update accounting, once per bot update before any layer acts (a dead bot returns below).
    sBotQuestMgr->UpdateActivity(me);
    // A finished landing air leg clears FLYING (BotSteer), before any layer steers.
    BotSteer::NoteAirLanding(me);
    // The position on the surface it walks on, before any layer (or the next heartbeat / cast) reads it.
    BotSteer::KeepOnSurface(me);
    // Diagnostic only: a z jump of more than 1.5 yd between two updates (Movement.z.jump).
    NoteSplineLift();
    // The trail and the last ledge drop the climb back reads (kept whatever the event log's state).
    NoteLedgeDrop(getMSTime());
    // A `.bots moveto` staging run owns the bot's update until it ends, whatever its goal.
    if (sBotQuestMgr->UpdateMoveTo(me))
        return;
    perfPrelude.Stop();

    if (slowDue)
    {
        BotPerf::Scope perfSpecTalent(BotPerf::Id::AISpecTalent);
        // Give a bot that never chose one a real damage specialization (the class's
        // `Initial` placeholder ships no rotation and no talent build). Before the
        // talent pass below, so the spec is already real when the compiled build for
        // it is applied, and before the goal layers, so the rotation, autogearing and
        // the combat posture all see the new spec on their next decision.
        sBotSpecMgr->UpdateBot(me, _specLayerClock.Take());

        // The level-dependent skill spells are learned at a level-up and at login only. A spell whose learn
        // condition names a zone (an evoker's Fire Breath is learned automatically outside the Forbidden Reach)
        // stays unlearned for a bot levelled inside that zone until it next logs in, so a zone change learns them.
        if (uint32 const zone = me->GetZoneId(); zone && zone != _skillSpellsZone)
        {
            if (_skillSpellsZone)
                me->UpdateSkillsForLevel();
            _skillSpellsZone = zone;
        }

        // Re-evaluate only when level, real specialization or active config changes.
        // The manager owns the bot-only guard and never queries the DB per tick.
        sBotTalentMgr->UpdateBot(me);
        perfSpecTalent.Stop();
    }

    // A player changes talents in a safe place before heading into a fight. A living bot out of combat with a talent
    // change still to apply (a commit whose action bars are loading) applies it where it stands before any goal
    // layer pulls, travels or follows on. A fight already under way is finished first: the hold is out of combat
    // only. A change that never lands releases the hold after `TALENT_HOLD_MAX_MS`.
    if (me->IsAlive() && !me->IsInCombat() && sBotTalentMgr->HasPendingChange(me))
    {
        uint32 const holdNow = getMSTime();
        if (!_talentHoldSinceMs)
        {
            _talentHoldSinceMs = holdNow;
            _talentHoldReleased = false;
            BotEvent("Combat", "spec", "talent_hold").Bot(me).Str("phase", "start").UInt("spec", uint32(me->GetPrimarySpecialization()))
                .UInt("level", me->GetLevel()).Emit();
        }
        if (!_talentHoldReleased)
        {
            if (getMSTimeDiff(_talentHoldSinceMs, holdNow) < TALENT_HOLD_MAX_MS)
                return;
            _talentHoldReleased = true;
            BotEvent("Combat", "spec", "talent_hold").Bot(me).Str("phase", "released")
                .UInt("held_ms", getMSTimeDiff(_talentHoldSinceMs, holdNow)).UInt("spec", uint32(me->GetPrimarySpecialization()))
                .UInt("level", me->GetLevel()).Emit();
        }
    }
    else if (_talentHoldSinceMs)
    {
        BotEvent("Combat", "spec", "talent_hold").Bot(me).Str("phase", _talentHoldReleased ? "released_end" : "applied")
            .UInt("held_ms", getMSTimeDiff(_talentHoldSinceMs, getMSTime())).Bool("in_combat", me->IsInCombat())
            .UInt("spec", uint32(me->GetPrimarySpecialization())).UInt("level", me->GetLevel()).Emit();
        _talentHoldSinceMs = 0;
        _talentHoldReleased = false;
    }

    // Stuck party: a bot that is *down* still gives the dungeon run
    // its tick. The run controller is otherwise reached from a living member alone
    // (`UpdateAI` returns at the corpse-recovery gate below, before
    // `BotDungeonMgr::UpdateBot`), so a party wiped to its last member would have no tick
    // left at all: neither the wipe's latch could open again nor the recovery bound
    // (`Bot.Dungeon.WipeRecoverySeconds` / `WipeMaxRecoveries`) could fire, and the
    // death that took the last member would go unrecorded. The controller runs its
    // downed book for exactly this caller (`BotDungeonMgr::UpdateWipeDowned`) -
    // movement is overridden because a corpse's movement belongs to its recovery,
    // never to the run.
    if (!me->IsAlive())
    {
        BotCastSiteScope const castSite(BotCastSite::Dungeon);
        sBotDungeonMgr->UpdateBot(me, diff, true, _dungeonMayHoldRunPlace);
    }

    // Corpse recovery is goal-independent: a dead/ghost bot must come back
    // before any other behaviour can run. Without this a bot that dies while
    // idling (e.g. under the leveling goal with no leader) would stay a ghost
    // forever.
    BotPerf::Scope perfCorpse(BotPerf::Id::AICorpse);
    if (HandleCorpseRecovery(diff))
    {
        StopFollow();
        return;
    }
    perfCorpse.Stop();

    // Keep the bot's equipment repaired. A questing bot repairs at a vendor
    // (BotVendorMgr); this call is the free repair for the other two cases: the
    // global simulated one (Bot.AutoRepair.Enabled) and the per-bot instance one
    // (Bot.AutoRepair.Instance, out of combat on a dungeon or raid map, where the
    // vendor and mount trips are refused). A broken weapon silently stops weapon
    // abilities (Slam returns SPELL_FAILED_EQUIPPED_ITEM_CLASS).
    uint32 const now = getMSTime();
    {
        BotPerf::Scope const perfUpkeep(BotPerf::Id::AIUpkeep);
        if (slowDue && now >= _nextRepairCheckMs)
        {
            _nextRepairCheckMs = now + 15000;
            sBotLootMgr->RepairEquipment(me);
        }
    }

    // The pet layer is a fight layer while the bot fights (the pet's victim, its taunt, its catch-up) and upkeep
    // otherwise (the stance, the starter pet).
    if (slowDue || EngagedThisTick(now))
    {
        BotPerf::Scope perfPet(BotPerf::Id::AIPet);

        // A bot's pet fights beside it. The core summons every player pet passive
        // (`CharmInfo`'s constructor, `Minion::InitStats`) and leaves the stance to the
        // client's pet bar, which a bot never sends, so a passive pet is set defensive:
        // it then joins the owner's attacks and harmful casts (`PetAI::OwnerAttacked`)
        // and answers its own attackers. A mounted or flying owner is skipped - the core
        // holds the pet passive for the ride and restores the stance it saved on dismount.
        if (Pet* const pet = me->GetPet())
        {
            if (pet->HasReactState(REACT_PASSIVE) && !me->IsMounted() && !me->IsInFlight())
            {
                pet->SetReactState(REACT_DEFENSIVE);
                BotEvent("Combat", "rotation", "pet_stance").Bot(me).Str("pet", pet->GetName()).UInt("pet_entry", pet->GetEntry()).Emit();
            }

            // Only the tank opens - a non-tank's pet does not fight a creature that is not already fighting the
            // party while the run's tank is alive (`PetAI` takes the owner's victim and its own picks); it comes back.
            if (now >= _petGateNextMs)
            {
                _petGateNextMs = now + BOT_FOLLOW_GATE_TEST_MS;

                // In a party with a tank the pet's taunt is not cast on its own: its autocast took a boss off the tank
                // and held it (Nek'zali's Hollowing Strikes stacked on two hunter pets instead of the raid's tanks).
                if (pet->IsAlive() && !sBotLfgMgr->IsPartyTank(me) && PartyHasTank())
                    for (uint8 pos = 0; pos < pet->GetPetAutoSpellSize();)
                    {
                        SpellInfo const* const info = sSpellMgr->GetSpellInfo(pet->GetPetAutoSpellOnPos(pos), DIFFICULTY_NONE);
                        if (!info || !info->HasEffect(SPELL_EFFECT_ATTACK_ME))
                        {
                            ++pos;
                            continue;
                        }
                        uint8 const before = pet->GetPetAutoSpellSize();
                        pet->ToggleAutocast(info, false);
                        if (CharmInfo* const charm = pet->GetCharmInfo())
                            charm->SetSpellAutocast(info, false);
                        BotEvent("Combat", "rotation", "pet_taunt_autocast").Bot(me).Str("pet", pet->GetName())
                            .UInt("spell", info->Id).Str("state", "off").Emit();
                        // ToggleAutocast leaves the list as it is for a spell the pet does not know as autocastable.
                        if (pet->GetPetAutoSpellSize() >= before)
                            ++pos;
                    }
                // A pet left behind in an instance - its owner jumped or dropped down a ledge the pet's navmesh path does
                // not take, so its chase and its follow stand still - is put beside the owner: farther than
                // BOT_PET_CATCHUP_YD from it and not moved for BOT_PET_STALL_MS, unless it stands at melee reach of its
                // victim (a pet fighting does not move).
                if (pet->IsAlive() && me->IsAlive() && me->GetMap()->IsDungeon() && !me->IsMounted() && !me->IsInFlight()
                    && pet->IsInMap(me))
                {
                    float const ownerYd = pet->GetExactDist(me);
                    if (ownerYd <= BOT_PET_CATCHUP_YD)
                        _petStallSinceMs = 0;
                    else
                    {
                        if (!_petStallSinceMs || pet->GetExactDist(_petStallPos) > BOT_PET_STALL_MOVE_YD)
                        {
                            _petStallPos = pet->GetPosition();
                            _petStallSinceMs = now ? now : 1;
                        }
                        uint32 const stalledMs = getMSTimeDiff(_petStallSinceMs, now);
                        Unit* const petVictim = pet->GetVictim();
                        if (stalledMs >= BOT_PET_STALL_MS && !(petVictim && pet->IsWithinMeleeRange(petVictim)))
                        {
                            PathGenerator path(pet);
                            bool const built = path.CalculatePath(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), false);
                            BotEvent("Combat", "pet", "catch_up").Bot(me).Str("pet", pet->GetName()).UInt("pet_entry", pet->GetEntry())
                                .Real("owner_yd", ownerYd).Real("pet_x", pet->GetPositionX()).Real("pet_y", pet->GetPositionY())
                                .Real("pet_z", pet->GetPositionZ()).UInt("path_type", built ? uint32(path.GetPathType()) : 0u)
                                .UInt("stalled_ms", stalledMs).Str("victim", petVictim ? petVictim->GetName() : std::string("none")).Emit();
                            pet->NearTeleportTo(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
                            _petStallSinceMs = 0;
                        }
                    }
                }
                // In an encounter the pet fights its owner's victim. A defensive pet keeps a living victim when its owner
                // attacks another (`PetAI::OwnerAttacked`), so after a kill it stays on whatever it picked next (an Echo of
                // Jawae across the room while its owner shoots the marked one): the owner commands the attack, as the pet
                // bar's Attack does.
                if (Unit* const ownerVictim = me->GetVictim(); ownerVictim && pet->IsAlive() && me->IsInCombat()
                    && !sBotLfgMgr->IsPartyTank(me) && pet->GetVictim() != ownerVictim && ownerVictim->IsAlive()
                    && pet->IsInMap(ownerVictim) && me->IsValidAttackTarget(ownerVictim) && pet->IsAIEnabled()
                    && BotEncounter::ActivePolicy(me))
                    if (PetAI* const petAI = dynamic_cast<PetAI*>(pet->AI()))
                    {
                        Unit* const was = pet->GetVictim();
                        BotEvent("Combat", "pet", "assist").Bot(me).Str("pet", pet->GetName()).UInt("pet_entry", pet->GetEntry())
                            .Str("from", was ? was->GetName() : std::string("none")).Str("from_guid", was ? was->GetGUID().ToString() : std::string())
                            .Str("to", ownerVictim->GetName()).Str("to_guid", ownerVictim->GetGUID().ToString())
                            .Real("pet_to_yd", pet->GetExactDist(ownerVictim)).Emit();
                        if (was)
                            pet->AttackStop();
                        if (CharmInfo* const charm = pet->GetCharmInfo())
                        {
                            charm->SetIsCommandAttack(true);
                            charm->SetIsAtStay(false);
                            charm->SetIsFollowing(false);
                            charm->SetIsCommandFollow(false);
                            charm->SetIsReturning(false);
                        }
                        petAI->_AttackStart(ownerVictim);
                    }
                // The owner's fighting guardians (a hunter's Animal Companion) attack a new target only when they have none,
                // so they take the owner's victim the same way.
                if (Unit* const ownerVictim = me->GetVictim(); ownerVictim && me->IsInCombat() && !sBotLfgMgr->IsPartyTank(me)
                    && ownerVictim->IsAlive() && me->IsValidAttackTarget(ownerVictim) && BotEncounter::ActivePolicy(me))
                {
                    std::vector<Creature*> guardians;
                    for (Unit* const controlled : me->m_Controlled)
                        if (controlled && controlled != pet && controlled->IsGuardian() && controlled->IsAlive()
                            && controlled->IsInMap(ownerVictim) && controlled->GetVictim() && controlled->GetVictim() != ownerVictim)
                            if (Creature* const guardian = controlled->ToCreature(); guardian && guardian->IsAIEnabled())
                                guardians.push_back(guardian);
                    for (Creature* const guardian : guardians)
                    {
                        Unit* const was = guardian->GetVictim();
                        BotEvent("Combat", "pet", "assist").Bot(me).Str("pet", guardian->GetName()).UInt("pet_entry", guardian->GetEntry())
                            .Str("from", was->GetName()).Str("from_guid", was->GetGUID().ToString())
                            .Str("to", ownerVictim->GetName()).Str("to_guid", ownerVictim->GetGUID().ToString())
                            .Real("pet_to_yd", guardian->GetExactDist(ownerVictim)).Emit();
                        guardian->AttackStop();
                        if (PetAI* const guardianAI = dynamic_cast<PetAI*>(guardian->AI()))
                            guardianAI->_AttackStart(ownerVictim);
                        else
                            guardian->AI()->AttackStart(ownerVictim);
                    }
                }
                UpdatePetCleaveSpot(pet);
                if (Unit* const petVictim = pet->GetVictim(); petVictim && pet->IsAlive()
                    && !sBotDungeonMgr->OpenAllowed(me, petVictim, "pet"))
                {
                    pet->AttackStop();
                    pet->GetMotionMaster()->Clear();
                    pet->GetMotionMaster()->MoveFollow(me, PET_FOLLOW_DIST, pet->GetFollowAngle());
                    if (CharmInfo* const charm = pet->GetCharmInfo())
                    {
                        charm->SetIsCommandAttack(false);
                        charm->SetIsFollowing(true);
                    }
                }
            }
        }

        // A core-race hunter bot never has a pet. Since 9.0.1 the client tames the first one and
        // `playercreateinfo_cast_spell` carries a Summon Pet row (SPELL_EFFECT_CREATE_TAMED_PET) only for the allied races, and a
        // bot never tames. With no pet at all (a dead one is the rotation's Revive Pet 982), out of combat, the bot casts its
        // race's starter Summon Pet on itself; `Spell::EffectCreateTamedPet` creates, saves and initialises the pet. Pet
        // utilities are learned at level 5, so the gate is Call Pet 883.
        if (now >= _petGrantNextMs)
        {
            _petGrantNextMs = now + 10000;
            TryGrantStarterPet();
        }
        perfPet.Stop();
    }

    // Autogearing is a general layer too: whatever the goal, wear looted
    // upgrades (the throttled scan is the catch-all after login, level-up and
    // a loot).
    if (slowDue)
        sBotGearMgr->UpdateBot(me, _gearLayerClock.Take());

    BotPerf::Scope perfUpkeep(BotPerf::Id::AIUpkeep);
    // Fight recording (a bool read when idle).
    sBotFightMgr->Tick(me, _fight);

    if (slowDue)
    {
        // Selling what the advisor does not wear. Without this the
        // bags silt up with duplicate and never-worn gear until a quest item no longer
        // fits - which blocks the whole ITEM-objective path (`CanStoreNewItem` has no
        // quest-item exception). The loot path sells under bag pressure; this is the
        // steady drip in between, and it runs *after* the gear pass so anything the
        // advisor wants is already worn.
        uint32 const sweepSeconds = uint32(sConfigMgr->GetIntDefault("Bot.AutoSell.Interval", 60));
        if (sweepSeconds && now >= _nextSurplusSweepMs)
        {
            _nextSurplusSweepMs = now + sweepSeconds * 1000;
            sBotLootMgr->SellSurplus(me, "sweep");
        }

        // And so is riding: a level-10 character's client teaches Apprentice Riding
        // and every account owns a ground mount, but a bot has neither a trainer nor
        // a mount journal. Idempotent and cheap, and
        // this catch-all also covers login and a level-up.
        sBotTravelMgr->EnsureMountAbility(me);

        // The Omnium Folio runes: the spec's default build, unless a stage file set the bot's runes.
        BotOmniumFolio::Ensure(me);
    }
    perfUpkeep.Stop();

    // The Dungeon Finder layer is not ticked here: it writes core finder and
    // bot-manager state that a map worker must not touch, so BotMgr::Update drives it on the
    // world thread (BotLfgMgr::WorldTick).

    BotPerf::Scope perfHazard(BotPerf::Id::AIHazardSpacing);
    // A bot standing in harmful magma/slime (Lava 372339) walks out of it before any layer acts, whatever its
    // goal, in or out of combat, retreating or resting: the step-out consumes the tick, so no rotation cast or chase
    // holds it in the liquid.
    if (UpdateLiquidHazard(now))
    {
        ClaimMove(MoveOwner::Liquid, "UpdateLiquidHazard", now + MOVE_CLAIM_HOLD_MS);
        return;
    }
    ReleaseMove(MoveOwner::Liquid);

    // A bot whose breath runs low under water swims up for air before any layer acts, whatever its goal, in or out of
    // combat: the surfacing consumes the tick, so no hold, wait or rotation cast keeps it under.
    if (UpdateBreath(now))
    {
        ClaimMove(MoveOwner::Breath, "UpdateBreath", now + MOVE_CLAIM_HOLD_MS);
        return;
    }
    ReleaseMove(MoveOwner::Breath);

    // The de-stack / caster-kite sweep, before the goal dispatch so it
    // also reaches a bot standing idle at a camp (the `Questing`/`Leveling` paths below return).
    // It only ever moves a *parked* bot or re-issues the chase a fighting one already holds.
    UpdateSpacing(now);
    perfHazard.Stop();

    // The bot's overarching goal dictates what it does:
    //   * Questing  -> BotQuestMgr walks a quest route;
    //   * Leveling  -> follow the party's real player (below);
    //   * None / no controller yet (raiding/dungeoning/pvping) -> idle.
    //
    // One state overrides the goal: the bot stands inside an instance that its
    // own guide route does not belong to (the Dungeon Finder put it there).
    // The quest controller freezes the route and *says so* -
    // this is the same predicate it guards its own step execution with, so a
    // bot is never held by one side and questing by the other - and the bot
    // behaves as a party member instead, whatever its goal is.
    BotPerf::Scope perfGoal(BotPerf::Id::AIGoal);
    // Read on a slow tick, and at once on a map or instance change (the in-instance dispatch below hangs on it).
    if (slowDue || !_goalReads.Valid || _goalReads.MapId != me->GetMapId() || _goalReads.InstanceId != me->GetInstanceId())
    {
        GoalReads reads;
        reads.Valid = true;
        reads.MapId = me->GetMapId();
        reads.InstanceId = me->GetInstanceId();
        BotGoal const readGoal = sBotMgr->GetBotGoal(me);
        sBotQuestMgr->ConsumeGoalChange(me);
        reads.Goal = uint8(readGoal);
        reads.InInstance = sBotQuestMgr->HoldsRouteInInstance(me);
        // The open-world party assist. Leveling bots only - the Questing half is
        // separate (the route owns its own target and its own walk, and pausing it is a
        // `BotQuestMgr` hold). Read quietly: the key's comment block lives in
        // `configs/bots.d/bots.conf`, a root-repo file a slice must not write (same reason as
        // `Bot.Spacing.Unstack`).
        reads.OpenWorldAssist = !reads.InInstance && readGoal == BotGoal::Leveling
            && sConfigMgr->GetBoolDefault("Bot.Assist.OpenWorld", false, true);
        // The Questing half is its own key; the route yields (a `BotQuestMgr` hold)
        // for the length of the player's fight, so it never shares the Leveling path below.
        reads.QuestingAssist = !reads.InInstance && readGoal == BotGoal::Questing
            && sConfigMgr->GetBoolDefault("Bot.Assist.OpenWorld.Questing", false, true);
        _goalReads = reads;
    }
    BotGoal const goal = BotGoal(_goalReads.Goal);
    bool const inInstance = _goalReads.InInstance;
    bool const openWorldAssist = _goalReads.OpenWorldAssist;
    bool const questingAssist = _goalReads.QuestingAssist;
    perfGoal.Stop();
    // In an instance the tank first claims an endangered party member's
    // attacker and taunts it. Rotation runs afterwards, so an ordinary damage
    // step cannot consume the global cooldown immediately before the taunt.
    // Everywhere else the class rotation still precedes goal execution.
    if (!inInstance)
    {
        BotCastSiteScope const castSite(BotCastSite::Rotation);
        sBotRotationMgr->UpdateBot(me, diff);
    }
    if (!inInstance)
    {
        _instancePartyState = -1;
        // The assist is the in-instance party's behaviour: leaving the instance
        // (or losing the route hold) ends it, and it lets go of the enemy it was
        // attacking rather than following it onto the world map. While the open-world assist is armed it owns the assist state,
        // so this teardown must not clear the pick it just made - it would
        // re-log one pick per tick and never hold a fight.
        if (!openWorldAssist && !_questAssistStartMs)
            StopPartyAssist("it is outside an instance with no open-world assist");

        // Outside an instance this call is only the bot's own
        // exit from a run it was part of (the finder's teardown, a teleport out,
        // or the state turning to `finished-dungeon`) - the run's summary line is
        // written when its last member has left. Inside the instance the run
        // controller is called below, after the party layer.
        // On any instanced map, in a fight or under a movement claim it runs every tick; on the open world out of
        // a fight it is the run exit's bookkeeping and runs on the slow interval.
        if (slowDue || EngagedThisTick(now) || me->GetMap()->Instanceable())
        {
            BotCastSiteScope const castSite(BotCastSite::Dungeon);
            sBotDungeonMgr->UpdateBot(me, _dungeonExitLayerClock.Take(), _hazardAvoidActive, _dungeonMayHoldRunPlace);
        }
    }

    // The Archaeology goal owns its own travel, survey, dig and solve.
    if (goal == BotGoal::Archaeology && !inInstance)
    {
        if (slowDue || EngagedThisTick(now))
            sBotArchaeologyMgr->UpdateBot(me, _archaeologyLayerClock.Take());
        StopFollow();
        return;
    }

    if (goal == BotGoal::Questing || inInstance)
    {
        // The quest controller runs every tick in a fight (its target layer) or under a movement claim, on the slow
        // interval otherwise, and also when its own action throttle comes due, so its steps keep their cadence.
        if (goal == BotGoal::Questing && (slowDue || EngagedThisTick(now)
            || (_questNextActionMs && int32(now - _questNextActionMs) >= 0)))
        {
            {
                BotPerf::Scope const perfAssist(BotPerf::Id::AIQuestingAssist);
                UpdateQuestingAssist(questingAssist);
            }
            // A no-op while the route is held (the manager returns before it can
            // move the bot, skip a step or write the cursor).
            BotCastSiteScope const castSite(BotCastSite::Quest);
            _questNextActionMs = 0;
            sBotQuestMgr->UpdateBot(me, _questLayerClock.Take(), &_questNextActionMs);
        }

        if (inInstance)
        {
            BotPerf::CountCall(BotPerf::Id::AIInstanceTick, false);
            {
                BotPerf::Scope const perfParty(BotPerf::Id::AIInstanceParty);
                UpdateInstanceParty();
            }
            // The party *runs* the instance. The run controller
            // owns the run's book (the pack, the pulls, the kills, the deaths)
            // and moves the puller - it comes after the party layer on purpose,
            // so a hazard escape that consumed this tick is not stomped by the
            // puller's own chase.
            {
                // The target of an encounter's walk-out cast is not walked back into its victim's reach by the run's chase.
                BotCastSiteScope const castSite(BotCastSite::Dungeon);
                sBotDungeonMgr->UpdateBot(me, diff, _hazardAvoidActive || _encounterWalkOut, _dungeonMayHoldRunPlace);
            }

            // The *strategy* owns the out-of-melee rule now.
            // A tank whose strategy compiles no out-of-melee rotation skips its
            // whole rotation while it is out of reach (today's behaviour, and the
            // finding the item is built on); a strategy that carries the ranged
            // engage and the gap closers - Voidspark's - keeps running and closes
            // the distance itself. The manager applies it, so the rule is one
            // place with the rotation that answers it.
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            sBotRotationMgr->UpdateBot(me, diff);
        }
        else
            StopFollow();

        return;
    }

    if (!me->IsAlive())
    {
        StopFollow();
        return;
    }

    if (goal != BotGoal::Leveling)
    {
        StopFollow();
        return;
    }

    // Outside an instance the Leveling follower's strategy is
    // the open-world assist - join the fight of the real player it follows, and
    // only that. With the key off (or no real player grouped) the call returns
    // false at once and this tick is exactly the follow it always was.
    // The follow and its open-world assist: every tick in a fight, on the slow interval otherwise.
    if (!slowDue && !EngagedThisTick(now))
        return;
    BotPerf::Scope const perfFollow(BotPerf::Id::AIFollow);
    if (openWorldAssist && UpdatePartyAssistOpenWorld())
        return;

    FollowPartyAnchor();
}

Player* BotAI::ResolvePartyAnchor()
{
    if (!sConfigMgr->GetBoolDefault("Bot.Follow.Enabled", true))
        return nullptr;

    Player* const anchor = ResolveFollowTarget();
    if (!anchor || anchor->GetMap() != me->GetMap())
        return nullptr;

    return anchor;
}

Player* BotAI::FollowPartyAnchor()
{
    Player* const anchor = ResolvePartyAnchor();
    if (!anchor)
    {
        StopFollow();
        return nullptr;
    }

    // The arc has one slot per follower, so it is only right for the party it was
    // measured against: a bot that started following before the rest of its group
    // was online (the auto-login pool brings bots in one at a time) would keep the
    // single point of a party of one. Re-derive the slot every tick and re-issue
    // the chase when it moved - a member joining or leaving moves every follower
    // behind it, and they walk to their new places.
    // The unstick walk (below) owns the movement until its spline ends or its time is up.
    uint32 const now = getMSTime();
    // The climb back's jump owns the movement until it lands or its time is up.
    if (_drop.UntilMs)
    {
        if (now < _drop.UntilMs && me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == EFFECT_MOTION_TYPE
            && !me->movespline->Finalized())
            return anchor;
        _drop.UntilMs = 0;
        float const ground = me->GetMap()->GetHeight(me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(),
            me->GetPositionZ() + 2.0f, true, 10.0f);
        Group const* group = me->GetGroup();
        BotEvent ev("Group", "follow", "climb_back");
        ev.Bot(me);
        GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
        ev.Str("what", "landed").Str("anchor", anchor->GetName()).Real("to_x", _drop.ToX).Real("to_y", _drop.ToY).Real("to_z", _drop.ToZ)
            .Real("off_yd", me->GetExactDist(_drop.ToX, _drop.ToY, _drop.ToZ)).Real("ground_z", ground)
            .Real("anchor_dz", me->GetPositionZ() - anchor->GetPositionZ()).Emit();
    }
    if (_followUnstickUntilMs)
    {
        if (now < _followUnstickUntilMs && !me->IsInCombat()
            && me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && !me->movespline->Finalized())
            return anchor;
        _followUnstickUntilMs = 0;
    }

    // In an instance the follower stands on a stop point picked by tests along the anchor's walked trail
    // (`UpdateStopFollow`), not on the slot arc's point beside the anchor: the arc's point lay off the navmesh over a
    // hole in Den of Nalorakk while the tank turned a corner, and its follow path ended on a dead-end lobe. The stop's
    // tests include the follow gate's aggro radius (`MemberMoveAllowed`, kind `follow`).
    if (me->GetMap()->IsDungeon())
    {
        _followGateHeld = false;
        UpdateStopFollow(anchor, now);
        return anchor;
    }

    FollowSlot const slot = ResolveFollowSlot(me, anchor);

    // In a dungeon run the slot point keeps out of every un-engaged hostile's aggro radius.
    if (FollowGateHolds(anchor, slot.Angle))
        return anchor;

    bool const following = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == FOLLOW_MOTION_TYPE;
    float const followDistance = sConfigMgr->GetFloatDefault("Bot.Follow.Distance", 2.0f);
    // A follow re-issued after another generator replaced it (the fight's chase, a step aside) is the
    // `resume` row: the walk back to the slot after a fight is a move like any other and is named.
    if (_followTarget != anchor->GetGUID())
        StartFollow(anchor, "start");
    else if (!following)
        StartFollow(anchor, "resume");
    else if (slot.Angle != _followSlotAngle)
        StartFollow(anchor, "slot");
    else if (!me->IsInCombat() && me->movespline->Finalized()
        && me->GetExactDist2d(anchor) > followDistance + BOT_FOLLOW_REPATH_SLACK_YARDS)
    {
        // `FollowMovementGenerator` paths again only when its target moves. A follower whose last path
        // ended short of the anchor (a fight's step-aside, a ledge, a path cut at a polygon edge) stands where it
        // stopped for as long as the anchor stands - and the anchor's walk now waits for it out of combat. The
        // standing follower re-issues its follow, at most every `BOT_FOLLOW_REPATH_MS`, so it paths from where it is.
        if (!_followRepathMs || getMSTimeDiff(_followRepathMs, now) >= BOT_FOLLOW_REPATH_MS)
        {
            // A re-issue that left the bot where the last one did counts toward the unstick; one that moved it resets it.
            bool const stood = _followNudges && std::hypot(me->GetPositionX() - _followNudgeX, me->GetPositionY() - _followNudgeY) < 0.5f;
            _followNudges = stood ? _followNudges + 1 : 1;
            _followNudgeX = me->GetPositionX();
            _followNudgeY = me->GetPositionY();
            _followRepathMs = now ? now : 1;

            if (_followNudges > BOT_FOLLOW_UNSTICK_NUDGES)
            {
                // The follow does not move it (a bot on an off-mesh step-aside spot): one row with what
                // the follow generator would path to - its slot point beside the anchor and the PathType from here -
                // then a walk to the anchor's own position, after which the follow is re-issued.
                float tx = 0.0f, ty = 0.0f, tz = 0.0f;
                anchor->GetNearPoint(me, tx, ty, tz, followDistance, anchor->ToAbsoluteAngle(_followSlotAngle));
                PathGenerator path(me);
                path.CalculatePath(tx, ty, tz, false);
                Group const* group = me->GetGroup();
                BotEvent ev("Group", "follow", "unstick");
                ev.Bot(me);
                GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
                ev.Str("anchor", anchor->GetName()).Real("anchor_yd", me->GetExactDist(anchor)).UInt("nudges", _followNudges - 1)
                    .Real("slot_x", tx).Real("slot_y", ty).Real("slot_z", tz).UInt("slot_path_type", uint32(path.GetPathType()))
                    .Real("slot_path_end_x", path.GetActualEndPosition().x).Real("slot_path_end_y", path.GetActualEndPosition().y)
                    .Real("slot_path_end_z", path.GetActualEndPosition().z)
                    .Real("anchor_x", anchor->GetPositionX()).Real("anchor_y", anchor->GetPositionY()).Real("anchor_z", anchor->GetPositionZ())
                    .Emit();
                _followNudges = 0;
                _followUnstickUntilMs = now + BOT_FOLLOW_UNSTICK_MS;
                if (MayMove(MoveOwner::Follow, "follow_unstick"))
                    BotSteer::MoveTo(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), "follow_unstick");
                return anchor;
            }
            StartFollow(anchor, "repath");
        }
    }
    else if (me->IsInCombat() || me->GetExactDist2d(anchor) <= followDistance + BOT_FOLLOW_REPATH_SLACK_YARDS)
        _followNudges = 0;  // a spline in flight between two re-issues does not reset the count: only being near does

    return anchor;
}

bool BotAI::FollowGateHolds(Player* anchor, float slotAngle)
{
    if (!me->GetMap()->IsDungeon() || sBotLfgMgr->IsPartyTank(me) || !sBotDungeonMgr->InRunOnMap(me))
    {
        _followGateHeld = false;
        return false;
    }

    uint32 const now = getMSTime();
    if (now < _followGateNextMs)
        return _followGateHeld;
    _followGateNextMs = now + BOT_FOLLOW_GATE_TEST_MS;

    // The point `FollowMovementGenerator` walks to: the follow distance plus both combat reaches from the anchor, on
    // the slot's bearing relative to the anchor's facing.
    float const distance = sConfigMgr->GetFloatDefault("Bot.Follow.Distance", 2.0f) + me->GetCombatReach() + anchor->GetCombatReach();
    float const bearing = anchor->GetOrientation() + slotAngle;
    float const sx = anchor->GetPositionX() + std::cos(bearing) * distance;
    float const sy = anchor->GetPositionY() + std::sin(bearing) * distance;
    float const sz = anchor->GetPositionZ();
    if (sBotDungeonMgr->MemberMoveAllowed(me, sx, sy, sz, "follow"))
    {
        if (_followGateHeld)
        {
            _followGateHeld = false;
            // The follow below is re-issued (the walk or stand this gate installed replaced it).
            me->GetMotionMaster()->Remove(POINT_MOTION_TYPE);
        }
        return false;
    }

    // Refused: the nearest point round the anchor, inside the party's gather radius, that is allowed, on the floor
    // and in the anchor's sight; with none, the bot stands where it is.
    struct Alt { float X, Y, Z, Off; };
    std::vector<Alt> alts;
    for (float radius : { 3.0f, 5.0f, 8.0f, 11.0f })
        for (uint32 i = 0; i < 12; ++i)
        {
            float const a = float(i) * float(2.0 * M_PI) / 12.0f;
            float const x = anchor->GetPositionX() + std::cos(a) * radius;
            float const y = anchor->GetPositionY() + std::sin(a) * radius;
            alts.push_back({ x, y, anchor->GetPositionZ(), std::hypot(x - sx, y - sy) + std::hypot(x - me->GetPositionX(), y - me->GetPositionY()) * 0.25f });
        }
    std::sort(alts.begin(), alts.end(), [](Alt const& l, Alt const& r) { return l.Off < r.Off; });
    bool found = false;
    Alt pick{};
    uint32 tested = 0;
    for (Alt const& alt : alts)
    {
        float const z = me->GetMap()->GetHeight(me->GetPhaseShift(), alt.X, alt.Y, alt.Z + 3.0f, true, 8.0f);
        if (!std::isfinite(z) || z <= INVALID_HEIGHT || std::fabs(z - alt.Z) > 3.0f)
            continue;
        if (++tested > BOT_FOLLOW_GATE_MAX_TESTS)
            break;
        if (!anchor->IsWithinLOS(alt.X, alt.Y, z + 2.0f) || !sBotDungeonMgr->MemberMoveAllowed(me, alt.X, alt.Y, z, "follow", 0.0f, false))
            continue;
        pick = { alt.X, alt.Y, z, alt.Off };
        found = true;
        break;
    }

    bool const wasHeld = _followGateHeld;
    _followGateHeld = true;
    MotionMaster* const motion = me->GetMotionMaster();
    if (me->HasUnitState(UNIT_STATE_FOLLOW))
        motion->Remove(FOLLOW_MOTION_TYPE);
    if (found)
    {
        if (me->GetExactDist2d(pick.X, pick.Y) > 1.5f && MayMove(MoveOwner::Follow, "follow_pick"))
            motion->MovePoint(0, pick.X, pick.Y, pick.Z);
    }
    else if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE
        || motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    if (!wasHeld)
        BotEvent("Group", "follow", "gate").Bot(me).Str("what", found ? "alternative" : "stand").Str("anchor", anchor->GetName())
            .Real("slot_x", sx).Real("slot_y", sy).Real("x", found ? pick.X : me->GetPositionX()).Real("y", found ? pick.Y : me->GetPositionY())
            .Real("anchor_yd", found ? anchor->GetExactDist2d(pick.X, pick.Y) : me->GetExactDist2d(anchor)).UInt("tested", tested).Emit();
    return true;
}

namespace
{
    /// A follower's stop point in an instance (`BotAI::UpdateStopFollow`). The stop is re-tested this often ...
    constexpr uint32 BOT_STOP_TEST_MS = 250;
    /// ... a follow layer that did not run for this long (a fight, a hop, a hazard) starts afresh: the follower first
    /// tests the spot it stands on.
    constexpr uint32 BOT_STOP_RESUME_MS = 1500;
    /// The band round the anchor (2D, from its position): a stop is picked at `Bot.Follow.Distance` + BOT_STOP_WANT_YD
    /// plus a random 0 .. BOT_STOP_WANT_SPREAD_YD along the anchor's trail, no nearer than `Bot.Follow.Distance` +
    /// BOT_STOP_NEAR_YD, and fails when the anchor stands more than `Bot.Follow.Distance` + BOT_STOP_FAR_YD from it (a
    /// spot the follower already stands on: + BOT_STOP_HERE_FAR_YD). The relaxed pass (no candidate passed) reaches
    /// BOT_STOP_RELAXED_FAR_YD, and the keep tier BOT_STOP_KEEP_FAR_YD: a follower standing on such a stop can be farther
    /// from the anchor than the walk hold's tighter release radius (`BotAI::StandsOnFollowStop`).
    constexpr float BOT_STOP_NEAR_YD = 1.0f;
    constexpr float BOT_STOP_WANT_YD = 2.5f;
    constexpr float BOT_STOP_WANT_SPREAD_YD = 1.5f;
    constexpr float BOT_STOP_FAR_YD = 7.0f;
    constexpr float BOT_STOP_HERE_FAR_YD = 5.0f;
    constexpr float BOT_STOP_RELAXED_FAR_YD = 7.5f;
    /// A follower with no passing candidate keeps its own spot within this (plus `Bot.Follow.Distance`) when it
    /// sees the anchor; a stop the raycast pulled back is judged against the near edge less a trail step, never below
    /// BOT_STOP_CLIPPED_NEAR_MIN_YD; a stop in a use link's mouth lies within this fraction of the link's radius.
    constexpr float BOT_STOP_KEEP_FAR_YD = 10.0f;
    constexpr float BOT_STOP_CLIPPED_NEAR_MIN_YD = 1.5f;
    constexpr float BOT_STOP_MOUTH_FRACTION = 0.8f;
    /// A stop's floor lies within this of the anchor's z.
    constexpr float BOT_STOP_Z_YD = 5.0f;
    /// The random offset of a candidate round its trail point: a bearing and BOT_STOP_JITTER_MIN_YD .. _MAX_YD.
    constexpr float BOT_STOP_JITTER_MIN_YD = 0.3f;
    constexpr float BOT_STOP_JITTER_MAX_YD = 1.0f;
    /// A candidate this close (2D) to another member or another member's claimed spot is drawn again.
    constexpr float BOT_STOP_SPREAD_YD = 0.3f;
    /// The follower is at its stop within this (2D).
    constexpr float BOT_STOP_ARRIVED_YD = 0.8f;
    /// Walks that ended short of a stop without moving the bot before the stop is dropped, and dropped stops in a row
    /// before the unstick walk to the anchor's own position.
    constexpr uint32 BOT_STOP_SHORT_WALKS = 2;
    constexpr uint32 BOT_STOP_UNREACHED_PICKS = 3;
    /// The anchor's trail: one point every BOT_STOP_TRAIL_STEP_YD, the last BOT_STOP_TRAIL_POINTS; a jump of more than
    /// BOT_STOP_TRAIL_JUMP_YD (a teleport, a fight the follower did not watch) starts it again. Candidates are taken
    /// along it up to BOT_STOP_TRAIL_BACK_YD from the anchor.
    constexpr float BOT_STOP_TRAIL_STEP_YD = 1.5f;
    constexpr size_t BOT_STOP_TRAIL_POINTS = 40;
    constexpr float BOT_STOP_TRAIL_JUMP_YD = 15.0f;
    constexpr float BOT_STOP_TRAIL_BACK_YD = 16.0f;
    /// The run's next target is part of the sight test when it stands within this of the candidate and the anchor sees it.
    constexpr float BOT_STOP_NEXT_TARGET_YD = 40.0f;
    /// A `none` pick row at most this often.
    constexpr uint32 BOT_STOP_NONE_RELOG_MS = 5000;
    /// A stop is taken only when the follower's own path reaches it - the path's end lies within
    /// BOT_STOP_REACH_YD of it (3D); a follower already this close stands on it. At most BOT_STOP_REACH_PATHS pathfinds
    /// run per pick (the rest of the candidates count as `reach_cap`). A held stop's reach is re-tested every
    /// BOT_STOP_REACH_TEST_MS, or as soon as the follower's z moved more than BOT_STOP_REACH_STEP_Z_YD (a drop, a jump).
    constexpr float BOT_STOP_REACH_YD = 1.5f;
    constexpr uint32 BOT_STOP_REACH_PATHS = 6;
    constexpr uint32 BOT_STOP_REACH_TEST_MS = 2000;
    constexpr float BOT_STOP_REACH_STEP_Z_YD = 1.5f;
    /// A follower out of combat with no stop that passes and its path to the anchor cut (another floor) holds
    /// this long, asking for a nav-link crossing or approach every tick meanwhile, then is teleported to the anchor's position.
    constexpr uint32 BOT_STOP_CUT_HOLD_MS = 15000;
    /// A member's ledge drop and its climb back (`BotAI::NoteLedgeDrop`, `BotAI::TryClimbBack`). The trail keeps
    /// a point every BOT_CLIMB_TRAIL_STEP_YD (2D) or BOT_CLIMB_TRAIL_STEP_Z_YD (z) for BOT_CLIMB_TRAIL_MS, at most
    /// BOT_CLIMB_TRAIL_POINTS; a 2D jump of more than BOT_CLIMB_TRAIL_JUMP_YD (a teleport) starts it again. A drop is a z
    /// fall of more than BOT_CLIMB_DROP_Z_YD under a trail point of the last BOT_CLIMB_DROP_RECENT_MS within
    /// BOT_CLIMB_DROP_RUN_YD (2D), or under the last update's position within BOT_CLIMB_TRAIL_JUMP_YD (2D). A cut follow path within BOT_CLIMB_DROP_WINDOW_MS of the drop (a fight can stand between
    /// them) jumps back to a pre-drop trail point within BOT_CLIMB_MAX_YD (2D), at least BOT_CLIMB_RISE_YD above the member,
    /// at least BOT_CLIMB_NOT_DROP_YD (2D) from where it landed, on a navmesh polygon within BOT_CLIMB_GROUND_YD of its z
    /// whose server ground agrees within BOT_CLIMB_GROUND_YD, with a complete path to the anchor that steps off no ledge.
    /// At most BOT_CLIMB_PATHS pathfinds per climb; the jump runs at BOT_CLIMB_JUMP_SPEED and owns the follow for at most
    /// BOT_CLIMB_FLIGHT_MS.
    constexpr float BOT_CLIMB_TRAIL_STEP_YD = 0.5f;
    constexpr float BOT_CLIMB_TRAIL_STEP_Z_YD = 0.25f;
    constexpr uint32 BOT_CLIMB_TRAIL_MS = 8000;
    constexpr size_t BOT_CLIMB_TRAIL_POINTS = 48;
    constexpr float BOT_CLIMB_TRAIL_JUMP_YD = 15.0f;
    constexpr float BOT_CLIMB_DROP_Z_YD = 1.5f;
    constexpr uint32 BOT_CLIMB_DROP_RECENT_MS = 3000;
    constexpr float BOT_CLIMB_DROP_RUN_YD = 3.0f;
    constexpr uint32 BOT_CLIMB_DROP_WINDOW_MS = 60000;
    constexpr float BOT_CLIMB_MAX_YD = 12.0f;
    constexpr float BOT_CLIMB_RISE_YD = 1.0f;
    constexpr float BOT_CLIMB_NOT_DROP_YD = 1.0f;
    constexpr float BOT_CLIMB_GROUND_YD = 0.5f;
    constexpr uint32 BOT_CLIMB_PATHS = 6;
    constexpr float BOT_CLIMB_JUMP_SPEED = 10.0f;
    constexpr uint32 BOT_CLIMB_FLIGHT_MS = 3000;
    /// The cut teleport is skipped while it cannot help - the follower still stands within this (3D) of both the
    /// anchor and the spot its last cut teleport put it on, or the anchor itself stands off the navmesh (its path is FARFROMPOLY_END, or no polygon within
    /// BotSteer::UNDERWORLD_POLY_YD of it): the follower keeps holding where it stands.
    constexpr float BOT_STOP_CUT_NEAR_YD = 5.0f;
    /// The stall of a follower's walk to its anchor (`BotAI::UpdateFollowStall`). Only a follower more than
    /// BOT_STALL_NEAR_YD from its goal is tracked. Within BOT_STALL_MS out of combat it must cut its distance to the goal
    /// by BOT_STALL_GAIN_YD or move BOT_STALL_MOVE_YD from where the window began: a walk round a corridor that winds away
    /// from the anchor first (the Den's south valley from the Hoardmonger respawn: 312 -> 530 yd straight-line while
    /// walking) moves, while a follower at a dead end or on a ledge above the anchor's trail (the Den's dream wing, 23 min,
    /// short legs that never descend) does neither. 30 s keeps the teleport inside the 60 s out-of-combat bound. A stalled
    /// follower asks for a nav-link approach first and is teleported BOT_STALL_LINK_ASK_MS later (past the approach's
    /// 2 s probe cadence) when none was taken. A jump of the anchor (a link crossing, a teleport) restarts the clock.
    constexpr float BOT_STALL_NEAR_YD = 30.0f;
    constexpr float BOT_STALL_GAIN_YD = 5.0f;
    constexpr float BOT_STALL_MOVE_YD = 20.0f;
    constexpr uint32 BOT_STALL_MS = 30000;
    constexpr uint32 BOT_STALL_LINK_ASK_MS = 2500;
    constexpr float BOT_STALL_ANCHOR_JUMP_YD = 15.0f;
    /// A stranded follower: its own path to the goal is NOPATH, or INCOMPLETE short of the polygon cap with its end more
    /// than BOT_STALL_NEAR_YD from the goal (a navmesh island it cannot walk off: a ledge a knockback threw it onto, a
    /// shelf above a drop whose links refused it). No walk of its own gets it nearer, so it is stuck after
    /// BOT_STALL_STRANDED_MS instead of BOT_STALL_MS, and its walking about on the island does not restart the window.
    /// The follow layer asks for a nav-link approach every probe while the anchor is far, so a link off the island
    /// is walked to within that window; the teleport is what is left when none is taken. The pathfinder is asked at most
    /// every BOT_STALL_STRANDED_PROBE_MS.
    constexpr uint32 BOT_STALL_STRANDED_MS = 12500;
    constexpr uint32 BOT_STALL_STRANDED_PROBE_MS = 1000;
    /// A held approach is dropped when the follower stands this near its anchor.
    constexpr float BOT_STALL_APPROACH_NEAR_ANCHOR_YD = 15.0f;

    /// The point \a s yards back along the polyline \a line (the anchor first); false past its end.
    bool PointAlong(std::vector<std::array<float, 3>> const& line, float s, float& x, float& y, float& z)
    {
        if (line.empty())
            return false;
        float walked = 0.0f;
        for (size_t i = 1; i < line.size(); ++i)
        {
            float const seg = std::hypot(line[i][0] - line[i - 1][0], line[i][1] - line[i - 1][1]);
            if (walked + seg >= s && seg > 0.0f)
            {
                float const f = (s - walked) / seg;
                x = line[i - 1][0] + (line[i][0] - line[i - 1][0]) * f;
                y = line[i - 1][1] + (line[i][1] - line[i - 1][1]) * f;
                z = line[i - 1][2] + (line[i][2] - line[i - 1][2]) * f;
                return true;
            }
            walked += seg;
        }
        return false;
    }
}

bool BotAI::SpotCrowded(Player const* me, float x, float y, float minYd, bool ownSpot)
{
    Group const* const group = me ? me->GetGroup() : nullptr;
    if (!group)
        return false;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player const* const member = reference.GetSource();
        if (!member || member == me || !member->IsInWorld() || member->GetMap() != me->GetMap())
            continue;
        if (std::hypot(member->GetPositionX() - x, member->GetPositionY() - y) < minYd
            && (!ownSpot || member->GetGUID().GetCounter() < me->GetGUID().GetCounter()))
            return true;
        float cx = 0.0f, cy = 0.0f;
        if (BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI()))
            if (ai->GetClaimedSpot(cx, cy) && std::hypot(cx - x, cy - y) < minYd
                && (!ownSpot || member->GetGUID().GetCounter() < me->GetGUID().GetCounter()))
                return true;
    }
    return false;
}

void BotAI::NoteAnchorTrail(Player* anchor)
{
    std::array<float, 3> const here{ anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ() };
    if (_anchorTrailOf != anchor->GetGUID())
    {
        _anchorTrail.clear();
        _anchorTrailOf = anchor->GetGUID();
    }
    if (!_anchorTrail.empty())
    {
        std::array<float, 3> const& last = _anchorTrail.back();
        float const step = std::hypot(here[0] - last[0], here[1] - last[1]);
        if (step > BOT_STOP_TRAIL_JUMP_YD || std::fabs(here[2] - last[2]) > BOT_STOP_TRAIL_JUMP_YD)
            _anchorTrail.clear();
        else if (step < BOT_STOP_TRAIL_STEP_YD)
            return;
    }
    _anchorTrail.push_back(here);
    while (_anchorTrail.size() > BOT_STOP_TRAIL_POINTS)
        _anchorTrail.pop_front();
}

bool BotAI::StopReached(float x, float y, float z, uint32& paths)
{
    if (me->GetExactDist(x, y, z) <= BOT_STOP_REACH_YD)
        return true;
    ++paths;
    PathGenerator path(me);
    path.CalculatePath(x, y, z, false);
    if (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE))
        return false;
    G3D::Vector3 const& end = path.GetActualEndPosition();
    return std::sqrt((end.x - x) * (end.x - x) + (end.y - y) * (end.y - y) + (end.z - z) * (end.z - z)) <= BOT_STOP_REACH_YD;
}

char const* BotAI::StopFails(Player* anchor, float x, float y, float z, float hi)
{
    if (std::hypot(anchor->GetPositionX() - x, anchor->GetPositionY() - y) > hi)
        return "band";
    if (std::fabs(anchor->GetPositionZ() - z) > BOT_STOP_Z_YD)
        return "z";
    if (_stopMouth.Has && std::hypot(x - _stopMouth.X, y - _stopMouth.Y) > _stopMouth.R)
        return "mouth";
    // The navmesh carries a straight walk from the anchor to it: a point over a hole or past a wall is not a stop.
    float rx = x, ry = y, rz = z;
    bool hit = false;
    if (BotSteer::MeshRay(me->GetMap(), me->GetPhaseShift(), anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(),
            rx, ry, rz, hit, 0.0f)
        && hit && std::hypot(rx - x, ry - y) > BOT_STOP_ARRIVED_YD)
        return "ray";
    // The sight test looks from the eye of a follower standing there: z is the navmesh polygon's height, the
    // follower stands on the ground the core's own position fix gives (`UpdateAllowedPositionZ`), the z the gather
    // test (`BotSteer::UnitsEyesMeet`) reads.
    float sz = z;
    me->UpdateAllowedPositionZ(x, y, sz);
    if (!BotEyesMeet(me->GetMap(), me->GetPhaseShift(), x, y, BotSteer::EyeZ(me->GetMap(), me->GetPhaseShift(), x, y, sz, me->GetCollisionHeight()), anchor))
        return "sight";
    // A stop in a liquid that hurts the follower: the liquid step-out walks it back out, and the stop walks it in again.
    if (!me->IsImmuneToEnvironmentalDamage() && (SpotInHarmfulLiquid(x, y, z) || SpotInHarmfulLiquid(x, y, sz)))
        return "liquid";
    if (!sBotDungeonMgr->MemberMoveAllowed(me, x, y, z, "follow", 0.0f, false))
        return "aggro";
    return nullptr;
}

bool BotAI::StandsOnFollowStop(ObjectGuid anchor, uint32 now) const
{
    if (!_following || _followTarget != anchor || !_stop.Has || !_stop.Arrived || !_stop.LastMs
        || getMSTimeDiff(_stop.LastMs, now) > BOT_STOP_RESUME_MS || !me->movespline->Finalized())
        return false;
    return std::hypot(me->GetPositionX() - _stop.X, me->GetPositionY() - _stop.Y) <= BOT_STOP_ARRIVED_YD;
}

void BotAI::UpdateStopFollow(Player* anchor, uint32 now)
{
    MotionMaster* const motion = me->GetMotionMaster();
    // A follow generator another path installed gives way to the stop.
    if (me->HasUnitState(UNIT_STATE_FOLLOW))
        motion->Remove(FOLLOW_MOTION_TYPE);

    bool const newTarget = _followTarget != anchor->GetGUID();
    bool const fresh = newTarget || !_following || !_stop.LastMs || getMSTimeDiff(_stop.LastMs, now) > BOT_STOP_RESUME_MS;
    if (fresh)
    {
        char const* const why = newTarget || !_following ? "start" : "resume";
        _followTarget = anchor->GetGUID();
        _following = true;
        if (!newTarget && (!_followResumeLogMs || getMSTimeDiff(_followResumeLogMs, now) >= BOT_FOLLOW_RESUME_RELOG_MS))
        {
            _followResumeLogMs = now ? now : 1;
            _followEventKey.clear();
        }
        EmitFollow("following", anchor, 0, 0, why);
        _stop = FollowStop();
        _stopReplans = 0;
        _stopCutSinceMs = 0;
        _stallBestMs = 0;
    }
    _stop.LastMs = now ? now : 1;
    NoteAnchorTrail(anchor);

    // A use link (the Den's Ethereal Pyres) owns the walk while it applies. A held nav-link approach walk runs
    // alone (the stop follow neither walks nor re-plans over it); after the anchor used the link, a follower still on the
    // near side walks to its own point in that mouth, where TryNavLinkCross takes the link, instead of toward the anchor's
    // position on the far side; while the anchor stands in the mouth, every stop lies inside it.
    BotDungeonMgr::UseLinkHint const useLink = sBotDungeonMgr->FollowUseLink(me, anchor);
    _stopMouth = StopMouth();
    if (useLink.What == BotDungeonMgr::UseLinkHint::Approach)
    {
        _stop.Has = false;
        // An approach held beside the anchor (a fall, a knockback, the anchor came back) is not the way.
        if (me->GetExactDist(anchor) <= BOT_STALL_APPROACH_NEAR_ANCHOR_YD && sBotDungeonMgr->DropNavApproach(me, "near_anchor"))
            return;
        // The approach's own progress toward the near mouth, by the stall rule (5 yd gain or 20 yd move in
        // 30 s out of combat); one that makes none is dropped and the follower teleported.
        UpdateFollowStall(anchor, now, useLink.Nx, useLink.Ny, useLink.Nz, STALL_GOAL_APPROACH_MOUTH);
        return;
    }
    if (useLink.What != BotDungeonMgr::UseLinkHint::None)
    {
        _stopMouth.Has = true;
        _stopMouth.X = useLink.Nx;
        _stopMouth.Y = useLink.Ny;
        _stopMouth.Z = useLink.Nz;
        _stopMouth.R = std::max(1.0f, useLink.Radius * BOT_STOP_MOUTH_FRACTION);
    }
    // A follower whose walk stopped gaining on its goal (the anchor; the near mouth after the anchor crossed a
    // use link from it) is stuck, whatever its path's shape (a corridor cut at the polygon cap or by a closed door too).
    {
        bool const crossed = useLink.What == BotDungeonMgr::UseLinkHint::Crossed;
        if (UpdateFollowStall(anchor, now, crossed ? useLink.Nx : anchor->GetPositionX(), crossed ? useLink.Ny : anchor->GetPositionY(),
                crossed ? useLink.Nz : anchor->GetPositionZ(), crossed ? STALL_GOAL_CROSSED_MOUTH : STALL_GOAL_ANCHOR))
            return;
    }

    if (useLink.What == BotDungeonMgr::UseLinkHint::Crossed)
    {
        if (_stop.Has && std::hypot(_stop.X - useLink.Nx, _stop.Y - useLink.Ny) <= _stopMouth.R)
        {
            WalkToStop(anchor, now);
            return;
        }
        if (now < _stop.NextTestMs)
            return;
        float px = useLink.Nx, py = useLink.Ny, pz = useLink.Nz;
        for (uint32 draw = 0; draw < 8; ++draw)
        {
            float const a = frand(0.0f, float(2.0 * M_PI));
            float const r = frand(0.5f, std::max(0.6f, _stopMouth.R * 0.75f));
            float x = useLink.Nx + std::cos(a) * r, y = useLink.Ny + std::sin(a) * r, z = useLink.Nz;
            bool hit = false;
            if (!BotSteer::MeshRay(me->GetMap(), me->GetPhaseShift(), useLink.Nx, useLink.Ny, useLink.Nz, x, y, z, hit) || hit
                || SpotCrowded(me, x, y, BOT_STOP_SPREAD_YD))
                continue;
            px = x;
            py = y;
            pz = z;
            break;
        }
        _stop = FollowStop();
        _stop.Has = true;
        _stop.X = px;
        _stop.Y = py;
        _stop.Z = pz;
        _stop.From = "use_link";
        _stop.LastMs = now ? now : 1;
        _stop.NextTestMs = now + BOT_STOP_TEST_MS;
        ClaimSpot(px, py);
        WalkToStop(anchor, now);
        return;
    }

    // An anchor past the steering horizon is walked to (the far leg's own planner), as the follow generator did.
    if (me->GetExactDist2d(anchor) > BotSteer::STEER_HORIZON_YD)
    {
        _stop.Has = false;
        if (MayMove(MoveOwner::Follow, "follow"))
            BotSteer::MoveTo(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), "follow");
        return;
    }

    if (now < _stop.NextTestMs)
        return;
    _stop.NextTestMs = now + BOT_STOP_TEST_MS;

    float const followDistance = sConfigMgr->GetFloatDefault("Bot.Follow.Distance", 2.0f);
    if (_stop.Has)
    {
        char const* fail = StopFails(anchor, _stop.X, _stop.Y, _stop.Z, followDistance
            + (_stop.Tier >= 3 ? BOT_STOP_KEEP_FAR_YD : _stop.Tier >= 2 ? BOT_STOP_RELAXED_FAR_YD : BOT_STOP_FAR_YD));
        // The follower's own path still reaches the held stop (a slower re-test, or at once after a z change).
        if (!fail && (now >= _stop.NextReachMs || std::fabs(me->GetPositionZ() - _stop.ReachZ) > BOT_STOP_REACH_STEP_Z_YD))
        {
            uint32 paths = 0;
            _stop.NextReachMs = now + BOT_STOP_REACH_TEST_MS;
            _stop.ReachZ = me->GetPositionZ();
            if (!StopReached(_stop.X, _stop.Y, _stop.Z, paths))
                fail = "reach";
        }
        // A follower standing on its stop also asks the gather hold's own question from where it stands (within
        // BOT_STOP_ARRIVED_YD of the stop): an eye line that grazes geometry passes at the stop and fails here.
        if (!fail && _stop.Arrived && me->movespline->Finalized() && !BotSteer::UnitsEyesMeet(anchor, me))
            fail = "sight_here";
        if (!fail)
        {
            WalkToStop(anchor, now);
            return;
        }
        _stopLastFail = fail;
        ++_stopReplans;
        _stop.Has = false;
    }
    PickFollowStop(anchor, now, fresh);
    if (_stop.Has)
        WalkToStop(anchor, now);
}

void BotAI::PickFollowStop(Player* anchor, uint32 now, bool fresh)
{
    float const followDistance = sConfigMgr->GetFloatDefault("Bot.Follow.Distance", 2.0f);
    float const nearYd = followDistance + BOT_STOP_NEAR_YD;
    float const farYd = followDistance + BOT_STOP_FAR_YD;
    float const relaxedYd = followDistance + BOT_STOP_RELAXED_FAR_YD;
    Map* const map = me->GetMap();
    PhaseShift const& phase = me->GetPhaseShift();
    float const ax = anchor->GetPositionX(), ay = anchor->GetPositionY(), az = anchor->GetPositionZ();

    // The soft tests: the party healer's reach and the run's next target in sight (when the anchor sees it).
    Player* healer = nullptr;
    Player* tank = nullptr;
    ResolvePartySightRoles(healer, tank);
    bool const meHealer = HoldsHealerPosture(me);
    float const healRange = sBotRotationMgr->HealRange(meHealer ? me : healer ? healer : me);
    std::vector<Player*> members;
    if (meHealer)
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* member = reference.GetSource())
                    if (member != me && member->IsAlive() && member->IsInMap(me))
                        members.push_back(member);
    Creature* next = sBotDungeonMgr->FollowNextTarget(me);
    if (next && !anchor->IsWithinLOSInMap(next))
        next = nullptr;
    auto softFails = [&](float x, float y, float z) -> char const*
    {
        if (healer && healer != me && healer->GetExactDist(x, y, z) > healRange)
            return "heal";
        if (meHealer)
            for (Player* member : members)
                if (member->GetExactDist(x, y, z) > healRange)
                    return "heal";
        if (next && next->GetExactDist2d(x, y) <= BOT_STOP_NEXT_TARGET_YD
            && !BotEyesMeet(map, phase, x, y, BotSteer::EyeZ(map, phase, x, y, z, me->GetCollisionHeight()), next))
            return "next_target";
        return nullptr;
    };

    std::map<std::string, uint32> fails;
    uint32 tested = 0;
    // The follower's own path reaches the candidate, the last and costliest test, at most
    // BOT_STOP_REACH_PATHS pathfinds per pick.
    uint32 paths = 0;
    auto reaches = [&](float x, float y, float z) -> bool
    {
        if (paths >= BOT_STOP_REACH_PATHS && me->GetExactDist(x, y, z) > BOT_STOP_REACH_YD)
        {
            ++fails["reach_cap"];
            return false;
        }
        if (StopReached(x, y, z, paths))
            return true;
        ++fails["reach"];
        return false;
    };
    auto take = [&](float x, float y, float z, char const* from, uint32 tier)
    {
        _stopCutSinceMs = 0;
        _stopPathCut = false;
        _stop = FollowStop();
        _stop.Has = true;
        _stop.X = x;
        _stop.Y = y;
        _stop.Z = z;
        _stop.From = from;
        _stop.Tier = tier;
        _stop.Tested = tested;
        _stop.Paths = paths;
        _stop.LastMs = now ? now : 1;
        _stop.NextTestMs = now + BOT_STOP_TEST_MS;
        _stop.NextReachMs = now + BOT_STOP_REACH_TEST_MS;
        _stop.ReachZ = me->GetPositionZ();
        ClaimSpot(x, y);
    };

    // A follower that stands (no walk in flight) where every test passes stays there.
    float const mx = me->GetPositionX(), my = me->GetPositionY(), mz = me->GetPositionZ();
    if (me->movespline->Finalized())
    {
        ++tested;
        float const d = std::hypot(mx - ax, my - ay);
        char const* why = d < nearYd ? "near" : nullptr;
        if (!why)
            why = StopFails(anchor, mx, my, mz, followDistance + BOT_STOP_HERE_FAR_YD);
        // The spot the follower stands on is judged from its real position, the question the held stop's
        // `sight_here` test asks: a spot that passed here and failed there would be taken and dropped every test.
        if (!why && !BotSteer::UnitsEyesMeet(anchor, me))
            why = "sight";
        if (!why && SpotCrowded(me, mx, my, BOT_STOP_SPREAD_YD, true))
            why = "crowded";
        if (!why)
            why = softFails(mx, my, mz);
        if (!why && !StopReached(mx, my, mz, paths))
            why = "reach";
        if (!why)
        {
            take(mx, my, mz, "here", 0);
            return;
        }
        ++fails[std::string("here_") + why];
    }

    // The anchor's walked route, the anchor first: a stop on it goes through the door and round the corner it took.
    std::vector<std::array<float, 3>> line;
    line.push_back({ ax, ay, az });
    for (auto it = _anchorTrail.rbegin(); it != _anchorTrail.rend(); ++it)
        if (std::hypot((*it)[0] - line.back()[0], (*it)[1] - line.back()[1]) > 0.05f)
            line.push_back(*it);

    float const want = followDistance + BOT_STOP_WANT_YD + frand(0.0f, BOT_STOP_WANT_SPREAD_YD);
    std::vector<float> along;
    along.push_back(want);
    for (float k = 1.0f; k <= BOT_STOP_TRAIL_BACK_YD; k += 1.0f)
    {
        if (want + k <= BOT_STOP_TRAIL_BACK_YD)
            along.push_back(want + k);
        if (want - k >= nearYd)
            along.push_back(want - k);
    }

    struct Base { float X, Y, Z; char const* From; };
    std::vector<Base> bases;
    // The anchor stands in a use link's mouth: the stop is a point of that mouth.
    if (_stopMouth.Has)
        for (uint32 i = 0; i < 12; ++i)
        {
            float const a = frand(0.0f, float(2.0 * M_PI));
            float const r = frand(0.0f, _stopMouth.R * 0.7f);
            bases.push_back({ _stopMouth.X + std::cos(a) * r, _stopMouth.Y + std::sin(a) * r, _stopMouth.Z, "mouth" });
        }
    for (float s : along)
    {
        float bx, by, bz;
        if (PointAlong(line, s, bx, by, bz))
            bases.push_back({ bx, by, bz, "trail" });
    }
    // A trail too short for the band (the anchor just arrived, or stood still): points round the anchor on the follower's
    // side, at a random bearing within a third of a turn either way.
    if (bases.size() < 4)
    {
        float const toMe = std::atan2(my - ay, mx - ax);
        for (uint32 i = 0; i < 10; ++i)
        {
            float const a = toMe + frand(-float(M_PI) / 3.0f, float(M_PI) / 3.0f);
            float const r = want + frand(-1.0f, 1.0f);
            bases.push_back({ ax + std::cos(a) * r, ay + std::sin(a) * r, az, "ring" });
        }
    }

    bool haveHard = false, haveRelaxed = false;
    Base hard{}, relaxed{};
    for (Base const& base : bases)
    {
        for (uint32 draw = 0; draw < 2; ++draw)
        {
            ++tested;
            float const a = frand(0.0f, float(2.0 * M_PI));
            float const r = frand(BOT_STOP_JITTER_MIN_YD, BOT_STOP_JITTER_MAX_YD);
            float x = base.X + std::cos(a) * r, y = base.Y + std::sin(a) * r, z = base.Z;
            bool hit = false;
            if (!BotSteer::MeshRay(map, phase, ax, ay, az, x, y, z, hit))
            {
                ++fails["no_mesh"];
                continue;
            }
            float const d = std::hypot(x - ax, y - ay);
            // A point the raycast pulled back (a wall or a mesh edge next to the anchor) is judged at the pulled-back
            // point against the band's near edge less one trail step.
            if (d < (hit ? std::max(BOT_STOP_CLIPPED_NEAR_MIN_YD, nearYd - BOT_STOP_TRAIL_STEP_YD) : nearYd)
                && !_stopMouth.Has)
            {
                ++fails[hit ? "near_clipped" : "near"];
                continue;
            }
            if (d > relaxedYd)
            {
                ++fails["band"];
                continue;
            }
            if (SpotCrowded(me, x, y, BOT_STOP_SPREAD_YD))
            {
                ++fails["crowded"];
                continue;
            }
            if (char const* why = StopFails(anchor, x, y, z, relaxedYd))
            {
                ++fails[why];
                continue;
            }
            if (d > farYd)
            {
                if (!haveRelaxed)
                {
                    if (!reaches(x, y, z))
                        continue;
                    haveRelaxed = true;
                    relaxed = { x, y, z, base.From };
                }
                ++fails["far"];
                continue;
            }
            if (char const* why = softFails(x, y, z))
            {
                if (!haveHard)
                {
                    if (!reaches(x, y, z))
                        continue;
                    haveHard = true;
                    hard = { x, y, z, base.From };
                }
                ++fails[why];
                continue;
            }
            if (!reaches(x, y, z))
                continue;
            take(x, y, z, base.From, 0);
            return;
        }
    }
    if (haveHard)
    {
        take(hard.X, hard.Y, hard.Z, hard.From, 1);
        return;
    }
    if (haveRelaxed)
    {
        take(relaxed.X, relaxed.Y, relaxed.Z, relaxed.From, 2);
        return;
    }

    // Nothing passes: a follower whose own spot sees the anchor (and is no farther than BOT_STOP_KEEP_FAR_YD, out of every
    // resting creature's reach) keeps it as its stop; any other walks to the anchor's own position (the walk hold waits for
    // it there).
    // The follower's own path to the anchor is cut when it is incomplete (or none) or ends on another floor
    // than the anchor's: a follower that stands below the anchor's floor neither keeps its spot nor walks at the anchor.
    // A path Detour cut to its first MAX_PATH_LENGTH polygons (a long way round: a member walking back from the entrance
    // after a revive) or that a closed door cut is no floor cut: that walk goes on as before.
    PathGenerator anchorPath(me);
    anchorPath.CalculatePath(ax, ay, az, false);
    ++paths;
    G3D::Vector3 const anchorEnd = anchorPath.GetActualEndPosition();
    bool const anchorLong = anchorPath.GetPolyLength() >= MAX_PATH_LENGTH;
    bool const anchorDoor = anchorPath.GetDoorCut().Cut;
    bool const cut = !anchorLong && !anchorDoor && ((anchorPath.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE))
        || std::fabs(anchorEnd.z - az) > BOT_STOP_Z_YD);
    _stopPathCut = cut;
    bool const keep = !cut && std::hypot(mx - ax, my - ay) <= followDistance + BOT_STOP_KEEP_FAR_YD
        && BotEyesMeet(map, phase, mx, my, BotSteer::EyeZ(map, phase, mx, my, mz, me->GetCollisionHeight()), anchor)
        && sBotDungeonMgr->MemberMoveAllowed(me, mx, my, mz, "follow", 0.0f, false);
    bool const far = !keep;
    if (!_stopNoneLogMs || getMSTimeDiff(_stopNoneLogMs, now) >= BOT_STOP_NONE_RELOG_MS)
    {
        _stopNoneLogMs = now ? now : 1;
        std::string why;
        for (auto const& f : fails)
            why += Trinity::StringFormat("{}{}:{}", why.empty() ? "" : ",", f.first, f.second);
        Group const* group = me->GetGroup();
        BotEvent ev("Group", "follow", "stop");
        ev.Bot(me);
        GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
        ev.Str("phase", "none").Str("anchor", anchor->GetName()).Real("anchor_yd", me->GetExactDist2d(anchor))
            .UInt("tested", tested).UInt("paths", paths).UInt("trail", uint32(line.size())).Str("fails", why)
            .Bool("to_anchor", far && !cut).Bool("kept", keep).Bool("fresh", fresh).Bool("cut", cut)
            .UInt("anchor_path_type", uint32(anchorPath.GetPathType())).Real("anchor_path_end_z", anchorEnd.z)
            .UInt("anchor_path_polys", anchorPath.GetPolyLength()).Bool("anchor_path_door", anchorDoor).Emit();
    }
    if (keep)
    {
        take(mx, my, mz, "keep", 3);
        return;
    }
    if (!cut || me->IsInCombat())
        _stopCutSinceMs = 0;
    else
    {
        // The cut holds the follower where it stands (no walk at an anchor it cannot reach) for
        // BOT_STOP_CUT_HOLD_MS, then it is teleported to the anchor's position - the way the reference bots bring a
        // follower that fell off the floor back to its master (mod-playerbots `AuriayaFallFromFloorAction`).
        _stop = FollowStop();
        _stop.LastMs = now ? now : 1;
        _stop.NextTestMs = now + BOT_STOP_TEST_MS;
        if (!_stopCutSinceMs)
        {
            _stopCutSinceMs = now ? now : 1;
            _stopCutPicks = 0;
            _stopCutHoldLogged = false;
        }
        ++_stopCutPicks;
        // A member that dropped off a ledge into a pocket under the anchor's floor (Shadowfang Keep's hall,
        // z 94 over 92) jumps back to where it stood before the drop, once per drop, ahead of the teleport.
        if (TryClimbBack(anchor, ax, ay, az, now))
        {
            _stopCutSinceMs = 0;
            return;
        }
        if (getMSTimeDiff(_stopCutSinceMs, now) < BOT_STOP_CUT_HOLD_MS)
            return;
        uint32 const holdMs = getMSTimeDiff(_stopCutSinceMs, now);
        // No teleport where it cannot help. A follower already beside the anchor gains nothing; an anchor off the
        // navmesh (the Den of Nalorakk tank in an unmeshed pit 12 yd under the floor, whose path from the floor above is
        // FARFROMPOLY_END) keeps every path cut, so the teleport would drop the follower beside it and repeat every
        // BOT_STOP_CUT_HOLD_MS. The follower holds where it stands until the anchor moves back onto the mesh (the
        // anchor's own underworld recovery) or the cut ends; one row per hold.
        float const anchorYd3 = std::sqrt((mx - ax) * (mx - ax) + (my - ay) * (my - ay) + (mz - az) * (mz - az));
        char const* holdWhy = nullptr;
        float anchorPolyYd = -1.0f;
        // A follower beside the anchor still gets the first teleport (a ledge or island a few yards off the anchor's floor
        // is a real cut); it holds only when it still stands where its last cut teleport put it, beside the same spot.
        if (anchorYd3 <= BOT_STOP_CUT_NEAR_YD && _stopCutTele.Has && _stopCutTele.MapId == me->GetMapId()
            && me->GetExactDist(_stopCutTele.X, _stopCutTele.Y, _stopCutTele.Z) <= BOT_STOP_CUT_NEAR_YD)
            holdWhy = "near";
        else if (anchorPath.GetPathType() & PATHFIND_FARFROMPOLY_END)
            holdWhy = "anchor_off_mesh";
        else
        {
            BotSteer::PolyHit const atAnchor = BotSteer::NearestPoly(BotSteer::NavQuery(map, phase, ax, ay), ax, ay, az,
                { BotSteer::UNDERWORLD_POLY_YD }, BotSteer::UNDERWORLD_POLY_YD);
            if (atAnchor.Found)
                anchorPolyYd = atAnchor.Dist;
            if (!atAnchor.Found || atAnchor.Dist > BotSteer::UNDERWORLD_POLY_YD)
                holdWhy = "anchor_off_mesh";
        }
        if (holdWhy)
        {
            if (!_stopCutHoldLogged)
            {
                _stopCutHoldLogged = true;
                Group const* group = me->GetGroup();
                BotEvent ev("Group", "follow", "unstick");
                ev.Bot(me);
                GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
                ev.Str("anchor", anchor->GetName()).Real("anchor_yd", anchorYd3).Str("why", "cut").Str("mode", "hold")
                    .Str("reason", holdWhy).Bool("teleported", false).UInt("hold_picks", _stopCutPicks).UInt("hold_ms", holdMs)
                    .Real("from_x", mx).Real("from_y", my).Real("from_z", mz)
                    .UInt("anchor_path_type", uint32(anchorPath.GetPathType())).UInt("anchor_path_polys", anchorPath.GetPolyLength())
                    .Real("anchor_path_end_x", anchorEnd.x).Real("anchor_path_end_y", anchorEnd.y).Real("anchor_path_end_z", anchorEnd.z)
                    .Real("anchor_poly_yd", anchorPolyYd)
                    .Real("anchor_x", ax).Real("anchor_y", ay).Real("anchor_z", az).Emit();
            }
            return;
        }
        _stopCutSinceMs = 0;
        float const fx = mx, fy = my, fz = mz;
        bool const ok = BotSteer::TeleportToSafeSpot(me, WorldLocation(me->GetMapId(), ax, ay, az, anchor->GetOrientation()));
        if (ok)
            _stopCutTele = { true, me->GetMapId(), ax, ay, az };
        Group const* group = me->GetGroup();
        BotEvent ev("Group", "follow", "unstick");
        ev.Bot(me);
        GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
        ev.Str("anchor", anchor->GetName()).Real("anchor_yd", std::sqrt((fx - ax) * (fx - ax) + (fy - ay) * (fy - ay) + (fz - az) * (fz - az)))
            .Str("why", "cut").Str("mode", "teleport").Bool("teleported", ok).UInt("hold_picks", _stopCutPicks)
            .UInt("hold_ms", holdMs)
            .Real("from_x", fx).Real("from_y", fy).Real("from_z", fz)
            .UInt("anchor_path_type", uint32(anchorPath.GetPathType())).UInt("anchor_path_polys", anchorPath.GetPolyLength())
            .Real("anchor_path_end_x", anchorEnd.x).Real("anchor_path_end_y", anchorEnd.y).Real("anchor_path_end_z", anchorEnd.z)
            .Real("anchor_x", ax).Real("anchor_y", ay).Real("anchor_z", az).Emit();
        _stopUnreached = 0;
        _anchorTrail.clear();
        return;
    }
    if (far)
    {
        _stop = FollowStop();
        _stop.LastMs = now ? now : 1;
        if (MayMove(MoveOwner::Follow, "follow_stop_anchor"))
            BotSteer::MoveTo(me, ax, ay, az, "follow_stop_anchor", nullptr, 0.5f, /*straightPath=*/true);
    }
    else if (me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
    {
        me->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
        me->StopMoving();
    }
}

void BotAI::WalkToStop(Player* anchor, uint32 now)
{
    MotionMaster* const motion = me->GetMotionMaster();
    float const off = std::hypot(me->GetPositionX() - _stop.X, me->GetPositionY() - _stop.Y);
    MovementGenerator const* const active = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    bool const ownWalk = _stop.Move && active && static_cast<void const*>(active) == _stop.Move
        && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
    if (off <= BOT_STOP_ARRIVED_YD && (!ownWalk || me->movespline->Finalized()))
    {
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        {
            motion->Remove(CHASE_MOTION_TYPE);
            me->StopMoving();
        }
        if (!_stop.Arrived)
        {
            _stop.Arrived = true;
            _stopUnreached = 0;
            // One row per stop reached: where, how it was picked, whether the follower standing there sees the anchor,
            // and the nearest other member (the spread).
            float nearest = -1.0f;
            std::string nearestName;
            if (Group const* const group = me->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player const* member = reference.GetSource())
                        if (member != me && member->IsInWorld() && member->GetMap() == me->GetMap())
                        {
                            float const d = me->GetExactDist2d(member);
                            if (nearest < 0.0f || d < nearest)
                            {
                                nearest = d;
                                nearestName = member->GetName();
                            }
                        }
            bool const sees = BotSteer::UnitsEyesMeet(me, anchor);
            Group const* group = me->GetGroup();
            BotEvent ev("Group", "follow", "stop");
            ev.Bot(me);
            GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
            ev.Str("phase", "arrived").Str("from", _stop.From).UInt("tier", _stop.Tier).UInt("tested", _stop.Tested)
                .UInt("paths", _stop.Paths).Str("anchor", anchor->GetName()).Real("anchor_yd", me->GetExactDist2d(anchor)).Bool("anchor_los", sees)
                .Real("nearest_yd", nearest).Str("nearest", nearestName).UInt("replans", _stopReplans)
                .Str("last_fail", _stopLastFail).Bool("in_combat", me->IsInCombat())
                .Real("stop_x", _stop.X).Real("stop_y", _stop.Y).Real("stop_z", _stop.Z).Emit();
            _stopReplans = 0;
        }
        return;
    }
    if (ownWalk && !me->movespline->Finalized())
        return;
    // A held walk (a cast, a root) resumes on its own.
    if (ownWalk && (me->HasUnitState(UNIT_STATE_NOT_MOVE) || me->IsMovementPreventedByCasting()))
        return;
    if (_stop.Issued)
    {
        // The last walk ended (or never started) short of the stop.
        if (std::hypot(me->GetPositionX() - _stop.IssueX, me->GetPositionY() - _stop.IssueY) < 1.0f)
            ++_stop.Short;
        if (_stop.Short >= BOT_STOP_SHORT_WALKS)
        {
            _stopLastFail = "unreached";
            ++_stopReplans;
            _stop.Has = false;
            if (++_stopUnreached >= BOT_STOP_UNREACHED_PICKS)
                StopUnstick(anchor, now, "unreached");
            return;
        }
    }
    _stop.Issued = true;
    _stop.IssueX = me->GetPositionX();
    _stop.IssueY = me->GetPositionY();
    if (!MayMove(MoveOwner::Follow, "follow_stop"))
        return;
    BotSteer::Issue issue;
    BotSteer::MoveTo(me, _stop.X, _stop.Y, _stop.Z, "follow_stop", &issue, 0.2f, /*straightPath=*/true);
    MovementGenerator const* const now_active = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    _stop.Move = issue.Issued && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE ? now_active : nullptr;
    if (!issue.Issued)
        ++_stop.Short;
}

bool BotAI::UpdateFollowStall(Player* anchor, uint32 now, float gx, float gy, float gz, uint8 goal)
{
    float const goalYd = me->GetExactDist(gx, gy, gz);
    float const ax = anchor->GetPositionX(), ay = anchor->GetPositionY(), az = anchor->GetPositionZ();
    // A new goal (the anchor, a mouth the anchor crossed from, an approach's mouth) keeps the window's start time and
    // start position and re-measures the best distance to the new goal: a follower whose approach is released and taken
    // again without moving must still reach the teleport.
    if (_stallBestMs && goal != _stallGoal)
        _stallBestYd = goalYd;
    _stallGoal = goal;
    bool const anchorJumped = goal != STALL_GOAL_APPROACH_MOUTH && _stallBestMs && std::sqrt((ax - _stallAnchorX) * (ax - _stallAnchorX)
        + (ay - _stallAnchorY) * (ay - _stallAnchorY) + (az - _stallAnchorZ) * (az - _stallAnchorZ)) > BOT_STALL_ANCHOR_JUMP_YD;
    _stallAnchorX = ax;
    _stallAnchorY = ay;
    _stallAnchorZ = az;
    if (_stallBestMs && !me->IsInCombat() && goalYd > BOT_STALL_NEAR_YD
        && (!_stallStrandProbeMs || getMSTimeDiff(_stallStrandProbeMs, now) >= BOT_STALL_STRANDED_PROBE_MS))
    {
        _stallStrandProbeMs = now ? now : 1;
        PathGenerator own(me);
        own.CalculatePath(gx, gy, gz, false);
        PathType const type = own.GetPathType();
        G3D::Vector3 const end = own.GetActualEndPosition();
        float const endGap = std::sqrt((end.x - gx) * (end.x - gx) + (end.y - gy) * (end.y - gy) + (end.z - gz) * (end.z - gz));
        _stallStranded = (type & PATHFIND_NOPATH)
            || ((type & PATHFIND_INCOMPLETE) && own.GetPolyLength() < MAX_PATH_LENGTH && endGap > BOT_STALL_NEAR_YD);
    }
    else if (!_stallBestMs || me->IsInCombat() || goalYd <= BOT_STALL_NEAR_YD)
        _stallStranded = false;
    bool const moved = _stallBestMs && !_stallStranded && me->GetExactDist(_stallX, _stallY, _stallZ) > BOT_STALL_MOVE_YD;
    if (me->IsInCombat() || goalYd <= BOT_STALL_NEAR_YD || anchorJumped || moved || !_stallBestMs
        || goalYd < _stallBestYd - BOT_STALL_GAIN_YD)
    {
        _stallX = me->GetPositionX();
        _stallY = me->GetPositionY();
        _stallZ = me->GetPositionZ();
        _stallBestMs = (me->IsInCombat() || goalYd <= BOT_STALL_NEAR_YD) ? 0 : (now ? now : 1);
        _stallBestYd = goalYd;
        return false;
    }
    uint32 const stalledMs = getMSTimeDiff(_stallBestMs, now);
    uint32 const stallMs = _stallStranded ? BOT_STALL_STRANDED_MS : BOT_STALL_MS;
    if (stalledMs < stallMs)
        return false;

    // An approach that made no progress is dropped and the follower goes to the teleport at once.
    bool const approachDropped = goal == STALL_GOAL_APPROACH_MOUTH && sBotDungeonMgr->DropNavApproach(me, "stalled");
    // Stuck: the link approach first (it owns the walk from the next tick, FollowUseLink's Approach hint) ...
    if (!approachDropped && sBotDungeonMgr->TryNavLinkApproach(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), "stalled"))
    {
        _stallBestMs = 0;
        return true;
    }
    if (!approachDropped && stalledMs < stallMs + BOT_STALL_LINK_ASK_MS)
        return false;

    // ... else the teleport to the anchor's position.
    PathGenerator path(me);
    path.CalculatePath(ax, ay, az, false);
    G3D::Vector3 const end = path.GetActualEndPosition();
    float const fx = me->GetPositionX(), fy = me->GetPositionY(), fz = me->GetPositionZ();

    // An anchor with no navmesh polygon within UNDERWORLD_POLY_YD stands off the mesh (fallen below an instance's
    // floor, stranded over a void): a follower put beside it is stranded with it. The follower holds where it stands
    // and the stall window starts over, so the teleport is asked again once the anchor is back on the mesh; one row per
    // window.
    {
        BotSteer::PolyHit const atAnchor = BotSteer::NearestPoly(BotSteer::NavQuery(me->GetMap(), me->GetPhaseShift(), ax, ay),
            ax, ay, az, { BotSteer::UNDERWORLD_POLY_YD }, BotSteer::UNDERWORLD_POLY_YD);
        if (!atAnchor.Found || atAnchor.Dist > BotSteer::UNDERWORLD_POLY_YD)
        {
            Group const* group = me->GetGroup();
            BotEvent ev("Group", "follow", "unstick");
            ev.Bot(me);
            GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
            ev.Str("anchor", anchor->GetName()).Real("anchor_yd", std::sqrt((fx - ax) * (fx - ax) + (fy - ay) * (fy - ay) + (fz - az) * (fz - az)))
                .Str("why", "stalled").Str("mode", "hold").Str("reason", "anchor_off_mesh").Bool("teleported", false)
                .UInt("hold_ms", stalledMs).Real("anchor_poly_yd", atAnchor.Found ? atAnchor.Dist : -1.0f)
                .Real("from_x", fx).Real("from_y", fy).Real("from_z", fz)
                .UInt("anchor_path_type", uint32(path.GetPathType()))
                .Real("anchor_x", ax).Real("anchor_y", ay).Real("anchor_z", az).Emit();
            _stallBestMs = now ? now : 1;
            _stallBestYd = goalYd;
            return false;
        }
    }

    bool const ok = BotSteer::TeleportToSafeSpot(me, WorldLocation(me->GetMapId(), ax, ay, az, anchor->GetOrientation()));
    Group const* group = me->GetGroup();
    BotEvent ev("Group", "follow", "unstick");
    ev.Bot(me);
    GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
    ev.Str("anchor", anchor->GetName()).Real("anchor_yd", std::sqrt((fx - ax) * (fx - ax) + (fy - ay) * (fy - ay) + (fz - az) * (fz - az)))
        .Str("why", "stalled").Str("mode", "teleport").Bool("teleported", ok).UInt("hold_ms", stalledMs).Bool("stranded", _stallStranded)
        .Str("goal", goal == STALL_GOAL_APPROACH_MOUTH ? "approach_mouth" : goal == STALL_GOAL_CROSSED_MOUTH ? "crossed_mouth" : "anchor")
        .Real("goal_yd", goalYd).Real("best_yd", _stallBestYd)
        .Real("from_x", fx).Real("from_y", fy).Real("from_z", fz)
        .UInt("anchor_path_type", uint32(path.GetPathType())).UInt("anchor_path_polys", path.GetPolyLength())
        .Bool("anchor_path_door", path.GetDoorCut().Cut)
        .Real("anchor_path_end_x", end.x).Real("anchor_path_end_y", end.y).Real("anchor_path_end_z", end.z)
        .Real("anchor_x", ax).Real("anchor_y", ay).Real("anchor_z", az).Emit();
    _stallBestMs = 0;
    _stopUnreached = 0;
    _stopCutSinceMs = 0;
    _stop = FollowStop();
    _stop.LastMs = now ? now : 1;
    _anchorTrail.clear();
    return true;
}

bool BotAI::RegroupUnstick(Player* anchor, uint32 heldMs, char const* hold)
{
    if (!anchor || !anchor->IsInWorld() || anchor->GetMap() != me->GetMap())
        return false;
    float const ax = anchor->GetPositionX(), ay = anchor->GetPositionY(), az = anchor->GetPositionZ();
    float const fx = me->GetPositionX(), fy = me->GetPositionY(), fz = me->GetPositionZ();
    float const anchorYd = std::sqrt((fx - ax) * (fx - ax) + (fy - ay) * (fy - ay) + (fz - az) * (fz - az));
    // An anchor with no navmesh polygon within UNDERWORLD_POLY_YD stands off the mesh: a member put beside it is
    // stranded with it.
    BotSteer::PolyHit const atAnchor = BotSteer::NearestPoly(BotSteer::NavQuery(me->GetMap(), me->GetPhaseShift(), ax, ay),
        ax, ay, az, { BotSteer::UNDERWORLD_POLY_YD }, BotSteer::UNDERWORLD_POLY_YD);
    bool const anchorOnMesh = atAnchor.Found && atAnchor.Dist <= BotSteer::UNDERWORLD_POLY_YD;
    bool const ok = anchorOnMesh && BotSteer::TeleportToSafeSpot(me, WorldLocation(me->GetMapId(), ax, ay, az, anchor->GetOrientation()));
    Group const* group = me->GetGroup();
    BotEvent ev("Group", "follow", "unstick");
    ev.Bot(me);
    GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
    ev.Str("anchor", anchor->GetName()).Real("anchor_yd", anchorYd).Str("why", "regroup").Str("mode", anchorOnMesh ? "teleport" : "hold")
        .Str("reason", anchorOnMesh ? "" : "anchor_off_mesh").Str("hold", hold ? hold : "").Bool("teleported", ok).UInt("hold_ms", heldMs)
        .Bool("stranded", _stallStranded).Real("from_x", fx).Real("from_y", fy).Real("from_z", fz)
        .Real("anchor_x", ax).Real("anchor_y", ay).Real("anchor_z", az).Emit();
    if (!ok)
        return false;
    uint32 const now = getMSTime();
    sBotDungeonMgr->DropNavApproach(me, "regroup");
    _stallBestMs = 0;
    _stallStranded = false;
    _stopUnreached = 0;
    _stopCutSinceMs = 0;
    _stop = FollowStop();
    _stop.LastMs = now ? now : 1;
    _anchorTrail.clear();
    return true;
}

void BotAI::StopUnstick(Player* anchor, uint32 now, char const* why)
{
    PathGenerator path(me);
    path.CalculatePath(_stop.X, _stop.Y, _stop.Z, false);
    Group const* group = me->GetGroup();
    BotEvent ev("Group", "follow", "unstick");
    ev.Bot(me);
    GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
    ev.Str("anchor", anchor->GetName()).Real("anchor_yd", me->GetExactDist(anchor)).UInt("nudges", _stopUnreached)
        .Str("why", why).Str("mode", "stop")
        .Real("slot_x", _stop.X).Real("slot_y", _stop.Y).Real("slot_z", _stop.Z).UInt("slot_path_type", uint32(path.GetPathType()))
        .Real("slot_path_end_x", path.GetActualEndPosition().x).Real("slot_path_end_y", path.GetActualEndPosition().y)
        .Real("slot_path_end_z", path.GetActualEndPosition().z)
        .Real("anchor_x", anchor->GetPositionX()).Real("anchor_y", anchor->GetPositionY()).Real("anchor_z", anchor->GetPositionZ())
        .Emit();
    _stopUnreached = 0;
    _stop = FollowStop();
    _stop.LastMs = now ? now : 1;
    _followUnstickUntilMs = now + BOT_FOLLOW_UNSTICK_MS;
    if (MayMove(MoveOwner::Follow, "follow_unstick"))
        BotSteer::MoveTo(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), "follow_unstick", nullptr, 0.5f,
            /*straightPath=*/true);
}

namespace
{
float HealthPct(Unit const* unit)
{
    return unit && unit->GetMaxHealth() ? 100.0f * float(unit->GetHealth()) / float(unit->GetMaxHealth()) : 0.0f;
}
}

void BotAI::NoteKill(Player* bot, Unit* attacker)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai)
        return;
    ai->FillKill(ai->_evKill, bot, attacker);
    sBotQuestMgr->NoteBotKilled(bot, attacker);
}

/// Spirit of Redemption absorbs a lethal hit and the death comes 15 s later from the aura ending, with no
/// `Unit::Kill`; the hit's attacker is stashed here and the death edge reads it when `_evKill` stayed empty.
void BotAI::NoteSpiritOfRedemption(Player* bot, Unit* attacker)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai)
        return;
    ai->_evSpiritHp = HealthPct(bot);
    ai->_evSpiritMs = getMSTime();
    ai->FillKill(ai->_evSpiritKill, bot, attacker);
}

void BotAI::FillKill(EvKill& k, Player* bot, Unit* attacker)
{
    BotAI* const ai = this;
    k = EvKill();
    k.Valid = true;
    bool const killer = attacker && attacker != bot;
    if (killer)
    {
        k.Cause = attacker->GetTypeId() == TYPEID_PLAYER ? "player" : "creature";
        k.KillerEntry = attacker->GetEntry();
        k.KillerGuid = attacker->GetGUID().ToString();
        k.KillerName = attacker->GetName();
        k.KillerLevel = attacker->GetLevelForTarget(bot);
        k.KillerRawLevel = attacker->GetLevel();
        k.KillerMaxHp = attacker->GetMaxHealth();
        // The fight that opened and killed the bot between two updates: its opener is the killer.
        ai->_evLethalGuid = attacker->GetGUID();
        uint32 attackers = 0;
        bool counted = false;
        for (Unit* const a : bot->getAttackers())
            if (a && a->IsAlive())
            {
                ++attackers;
                counted = counted || a == attacker;
            }
        ai->_evAttackersLast = std::max(ai->_evAttackersLast, attackers + (counted ? 0u : 1u));
    }
    else if (ai->_evEnvMs && getMSTimeDiff(ai->_evEnvMs, getMSTime()) <= 2000)
    {
        k.Cause = "environmental";
        k.EnvType = ai->_evEnvType;
    }
    else
        k.Cause = "self";
    k.BotMaxHp = bot->GetMaxHealth();
    k.Map = bot->GetMapId();
    k.X = bot->GetPositionX();
    k.Y = bot->GetPositionY();
    k.Z = bot->GetPositionZ();
    k.Instance = bot->GetMap() && bot->GetMap()->IsDungeon();
}

namespace
{
    /// The bot a heal or a hit is credited to - the unit itself, or the player owning the pet, guardian or
    /// totem that landed it - when that player is a bot; nullptr otherwise (a real player, a creature, no unit).
    Player* CreditedBot(Unit* unit)
    {
        if (!unit)
            return nullptr;
        Player* const player = unit->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!player || !player->GetSession() || !player->GetSession()->IsBotSession())
            return nullptr;
        return player;
    }
}

void BotAI::NoteHealDone(HealInfo const& healInfo, bool crit, bool periodic)
{
    // A direct heal the bot's own spell landed on any unit verifies an area heal (always, events or not).
    if (!periodic && healInfo.GetSpellInfo() && healInfo.GetHealer() && healInfo.GetHealer()->GetTypeId() == TYPEID_PLAYER)
    {
        Player* const healerPlayer = healInfo.GetHealer()->ToPlayer();
        if (healerPlayer->GetSession() && healerPlayer->GetSession()->IsBotSession())
        {
            sBotRotationMgr->NoteHealLanded(healerPlayer, healInfo.GetSpellInfo()->Id, healInfo.GetTarget());
            NoteGroupCooldownHit(healerPlayer, ObjectGuid::Empty, ObjectGuid::Empty, healInfo.GetSpellInfo()->Id, healInfo.GetTarget());
        }
    }
    // The fight's effective healing: the target planner's strategy reads the healers' rate.
    if (Player* const credited = CreditedBot(healInfo.GetHealer()); credited && healInfo.GetEffectiveHeal())
        if (BotAI* const ai = dynamic_cast<BotAI*>(credited->GetAI()))
        {
            if (!ai->_fightHealingSinceMs)
                ai->_fightHealingSinceMs = getMSTime() ? getMSTime() : 1;
            ai->_fightHealing += healInfo.GetEffectiveHeal();
        }
    if (!sBotEventLog->HealAmountsEnabled())
        return;
    Unit* const healer = healInfo.GetHealer();
    Unit* const target = healInfo.GetTarget();
    Player* const bot = CreditedBot(healer);
    if (!bot || !target)
        return;
    // `amount` is the heal as rolled (crit and modifiers in, before the heal absorb); the absorb takes its part first,
    // `effective` is the health the target gained and the rest is overheal.
    uint32 const amount = healInfo.GetOriginalHeal();
    uint32 const absorbed = healInfo.GetAbsorb();
    // A heal of 0 with nothing absorbed (a Health Leech that heals nothing) is no event.
    if (amount == 0 && absorbed == 0)
        return;
    uint32 const effective = healInfo.GetEffectiveHeal();
    uint32 const landed = amount > absorbed ? amount - absorbed : 0;
    uint32 const overheal = landed > effective ? landed - effective : 0;
    BotEvent ev("Combat", "heal", "done");
    ev.Bot(bot).UInt("spell", healInfo.GetSpellInfo() ? healInfo.GetSpellInfo()->Id : 0)
        .Str("target", target->GetName()).Str("target_guid", target->GetGUID().ToString()).UInt("target_entry", target->GetEntry())
        .UInt("amount", amount).UInt("effective", effective).UInt("overheal", overheal).UInt("absorbed", absorbed)
        .Bool("crit", crit).Bool("periodic", periodic)
        .UInt("target_hp", target->GetHealth()).UInt("target_max_hp", target->GetMaxHealth()).Real("target_hp_pct", target->GetHealthPct());
    if (healer != bot)
        ev.Str("source", healer->GetName()).UInt("source_entry", healer->GetEntry());
    ev.Emit();
}

void BotAI::NoteDamageDone(Unit* attacker, Unit* victim, uint32 amount, uint32 damageType, SpellInfo const* spellInfo, bool killed)
{
    sBotRotationMgr->NoteDamageDealt(attacker, victim, amount);
    if (!victim)
        return;
    Player* const bot = CreditedBot(attacker);
    if (!bot)
        return;
    // The fight's damage and the damage per unit: a target order's outcome and the dealer's rate the target planner reads.
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()); ai && victim != bot)
    {
        if (!ai->_fightDamageSinceMs)
            ai->_fightDamageSinceMs = getMSTime() ? getMSTime() : 1;
        ai->_fightDamage += amount;
        ai->_damageByUnit[victim->GetGUID()] += amount;
    }
    if (!sBotEventLog->HealAmountsEnabled())
        return;
    char const* kind = "melee";
    switch (DamageEffectType(damageType))
    {
        case SPELL_DIRECT_DAMAGE: kind = "spell"; break;
        case DOT: kind = "periodic"; break;
        case DIRECT_DAMAGE: kind = spellInfo ? "spell" : "melee"; break;
        default: kind = "other"; break;
    }
    BotEvent ev("Combat", "damage", "done");
    ev.Bot(bot).UInt("spell", spellInfo ? spellInfo->Id : 0).Str("target", victim->GetName())
        .Str("target_guid", victim->GetGUID().ToString()).UInt("target_entry", victim->GetEntry())
        .UInt("amount", amount).Str("kind", kind).Bool("killed", killed);
    if (attacker != bot)
        ev.Str("source", attacker->GetName()).UInt("source_entry", attacker->GetEntry());
    ev.Emit();
}

namespace
{
    constexpr uint32 SPELL_MONK_STAGGER_PERCENT = 115069;

    struct AbsorbPart { ObjectGuid victim; uint32 spell; uint32 amount; uint32 ms; };
    /// The absorbing auras' parts of the hit being resolved on this thread; taken by the damage log that follows in the same call.
    thread_local std::vector<AbsorbPart> t_absorbParts;

    struct TakenRow
    {
        Unit* attacker = nullptr;
        Unit* victim = nullptr;
        uint32 spell = 0;
        uint32 school = 0;
        char const* kind = "other";
        char const* outcome = "normal";
        uint32 original = 0;       // the packet's original damage: the hit before the absorb, resist and block of this row
        uint32 damage = 0;         // the packet's damage: what DealDamage was given
        uint32 absorbed = 0;
        uint32 blocked = 0;
        uint32 resisted = 0;
        bool avoided = false;
        bool killed = false;
        bool healthKnown = true;   // false: only `damage` is known (a melee kill's overkill)
        uint32 preHitHealth = 0;   // 0 = not carried by the packet
        bool beforeHit = false;    // the packet is sent before the damage is dealt (a melee swing): the victim's health is the pre-hit one
        bool melee = false;        // a melee swing row: carries the victim's mitigation fields below
        uint32 clean = 0;          // the swing's CleanDamage: the armor reduction plus the blocked or avoided part
        uint32 armor = 0;          // the victim's armor at the swing
        float versDr = 0.0f;       // the victim's versatility damage reduction, percent
        std::string takenAuras;    // the victim's damage-taken percent auras on the swing's school: `spell:amount`
        float blockPct = 0.0f, critBlockPct = 0.0f, parryPct = 0.0f, dodgePct = 0.0f;   // the victim's chances at the swing
    };

    void EmitTaken(TakenRow const& r)
    {
        Unit* const victim = r.victim;
        std::vector<std::pair<uint32, uint32>> merged;
        uint32 staggered = 0, partsSum = 0;
        uint32 const now = getMSTime();
        t_absorbParts.erase(std::remove_if(t_absorbParts.begin(), t_absorbParts.end(), [&](AbsorbPart const& a)
        {
            bool const mine = a.victim == victim->GetGUID();
            if (mine && now - a.ms <= 1000)
            {
                if (a.spell == SPELL_MONK_STAGGER_PERCENT)
                    staggered += a.amount;
                partsSum += a.amount;
                auto it = std::find_if(merged.begin(), merged.end(), [&](auto const& m) { return m.first == a.spell; });
                if (it != merged.end())
                    it->second += a.amount;
                else
                    merged.emplace_back(a.spell, a.amount);
            }
            return mine || now - a.ms > 1000;
        }), t_absorbParts.end());
        // An absorb with no SpellAbsorbLog (split damage): the remainder is listed as aura 0.
        if (!r.avoided && partsSum < r.absorbed)
            merged.emplace_back(0, r.absorbed - partsSum);
        std::string text;
        for (auto const& [spell, amount] : merged)
        {
            if (!text.empty())
                text += ',';
            text += std::to_string(spell) + ':' + std::to_string(amount);
        }
        // DealDamage removes damage / the victim's health multiplier for this attacker (the packet carries the damage before it).
        double const healthMult = r.attacker ? victim->GetHealthMultiplierForTarget(r.attacker) : 1.0;
        double const damageMult = r.attacker ? r.attacker->GetDamageMultiplierForTarget(victim) : 1.0;
        uint32 removed = healthMult > 0.0 ? uint32(r.damage / healthMult) : r.damage;
        uint32 overkill = 0;
        bool killed = r.killed;
        if (r.preHitHealth)
        {
            if (removed >= r.preHitHealth)
            {
                killed = true;
                overkill = removed - r.preHitHealth;
                removed = r.preHitHealth;
            }
        }
        BotEvent ev("Combat", "damage", "taken");
        ev.Bot(victim->ToPlayer());
        if (r.attacker)
            ev.Str("source", r.attacker->GetName()).Str("source_guid", r.attacker->GetGUID().ToString()).UInt("source_entry", r.attacker->GetEntry());
        else
            ev.Str("source", "").Str("source_guid", "").UInt("source_entry", 0);
        ev.UInt("spell", r.spell).UInt("school", r.school).Str("kind", r.kind).Str("outcome", r.outcome)
            .UInt("original", r.original).UInt("damage", r.damage).Real("damage_mult", damageMult).Real("health_mult", healthMult)
            .UInt("health_removed", r.avoided ? 0 : removed).UInt("overkill", overkill).UInt("absorbed", r.absorbed).Str("absorbs", text)
            .UInt("blocked", r.blocked).UInt("resisted", r.resisted).UInt("staggered", staggered)
            .UInt("hp", r.beforeHit ? (killed ? 0 : victim->GetHealth() - removed) : victim->GetHealth()).UInt("max_hp", victim->GetMaxHealth()).Bool("killed", killed);
        if (r.melee)
            ev.UInt("clean", r.clean).UInt("armor", r.armor).Real("vers_dr", r.versDr).Str("taken_auras", r.takenAuras)
                .Real("block_pct", r.blockPct).Real("crit_block_pct", r.critBlockPct).Real("parry_pct", r.parryPct).Real("dodge_pct", r.dodgePct);
        ev.Emit();
    }

    char const* DamageKind(bool periodic) { return periodic ? "periodic" : "spell"; }
}

bool BotAI::IsBotVictim(Unit const* victim)
{
    if (!sBotEventLog->HealAmountsEnabled())
        return false;
    if (!victim || !victim->IsPlayer())
        return false;
    Player const* const player = victim->ToPlayer();
    return player->GetSession() && player->GetSession()->IsBotSession();
}

void BotAI::NoteAbsorbPart(Unit const* victim, uint32 spellId, uint32 amount)
{
    if (!amount || !IsBotVictim(victim))
        return;
    t_absorbParts.push_back({ victim->GetGUID(), spellId, amount, getMSTime() });
}

void BotAI::NoteWhiteHitDone(Unit* attacker, Unit* victim, WeaponAttackType attType, uint32 spell, char const* outcome, uint32 original, uint32 absorbed)
{
    if (!sBotEventLog->HealAmountsEnabled() || !attacker || !victim)
        return;
    Player* const bot = attacker->ToPlayer();
    if (!bot)
    {
        // A bot's pet or guardian swing: the owner's row, so a window over the bot sums its pets' melee too.
        Player* const owner = attacker->GetOwnerGUID().IsPlayer() ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (owner && owner->GetSession() && owner->GetSession()->IsBotSession())
            BotEvent("Combat", "damage", "pet_white").Bot(owner).Str("caster", attacker->GetName()).UInt("caster_entry", attacker->GetEntry())
                .Str("outcome", outcome).UInt("original", original).UInt("absorbed", absorbed).UInt("target_entry", victim->GetEntry()).Emit();
        return;
    }
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;
    UnitMods const unitMod = attType == OFF_ATTACK ? UNIT_MOD_DAMAGE_OFFHAND : attType == RANGED_ATTACK ? UNIT_MOD_DAMAGE_RANGED : UNIT_MOD_DAMAGE_MAINHAND;
    float autoPct = 1.0f;
    std::string auras;
    auto note = [&auras](AuraEffect const* eff)
    {
        if (!auras.empty())
            auras += ',';
        auras += std::to_string(eff->GetId()) + ':' + std::to_string(eff->GetAmount());
    };
    for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOD_AUTOATTACK_DAMAGE))
    {
        AddPct(autoPct, eff->GetAmount());
        note(eff);
    }
    for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE))
        if (eff->GetMiscValue() & SPELL_SCHOOL_MASK_NORMAL)
            note(eff);
    char const* hand = attType == OFF_ATTACK ? "off" : attType == RANGED_ATTACK ? "ranged" : "main";
    BotEvent("Combat", "damage", "white").Bot(bot).UInt("spell", spell).Str("hand", hand).Str("outcome", outcome)
        .UInt("original", original).UInt("absorbed", absorbed).UInt("target_entry", victim->GetEntry())
        .Real("ap", bot->GetTotalAttackPowerValue(attType))
        .Real("phys_pct", bot->m_activePlayerData->ModDamageDonePercent[SPELL_SCHOOL_NORMAL])
        .Real("auto_pct", autoPct).Real("total_pct", bot->GetPctModifierValue(unitMod, TOTAL_PCT))
        .Real("vers_pct", bot->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + bot->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY))
        .Str("auras", auras).Emit();
}

void BotAI::NoteMeleeTaken(CalcDamageInfo const* info)
{
    if (info->TargetState != VICTIMSTATE_IS_IMMUNE && info->TargetState != VICTIMSTATE_EVADES && info->TargetState != VICTIMSTATE_DODGE
        && info->TargetState != VICTIMSTATE_PARRY && !(info->HitInfo & HITINFO_MISS))
        NoteWhiteHitDone(info->Attacker, info->Target, info->AttackType, 0,
            (info->HitInfo & HITINFO_CRITICALHIT) ? "crit" : (info->HitInfo & HITINFO_GLANCING) ? "glancing" : (info->HitInfo & HITINFO_BLOCK) ? "block" : "normal",
            info->OriginalDamage, info->Absorb);
    Unit* const victim = info->Target;
    if (!IsBotVictim(victim))
        return;
    TakenRow r;
    r.attacker = info->Attacker;
    r.victim = victim;
    r.kind = "melee";
    r.school = info->DamageSchoolMask;
    r.melee = true;
    r.clean = info->CleanDamage;
    r.armor = victim->GetArmor();
    if (Player const* const victimPlayer = victim->ToPlayer())
    {
        r.versDr = victimPlayer->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_TAKEN) + victimPlayer->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY) / 2.0f;
        r.blockPct = victimPlayer->m_activePlayerData->BlockPercentage;
        r.parryPct = victimPlayer->m_activePlayerData->ParryPercentage;
        r.dodgePct = victimPlayer->m_activePlayerData->DodgePercentage;
        r.critBlockPct = victimPlayer->GetTotalAuraModifier(SPELL_AURA_MOD_BLOCK_CRIT_CHANCE);
    }
    for (AuraType type : { SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, SPELL_AURA_MOD_MELEE_DAMAGE_TAKEN_PCT })
        for (AuraEffect const* eff : victim->GetAuraEffectsByType(type))
        {
            if (type == SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN && !(eff->GetMiscValue() & info->DamageSchoolMask))
                continue;
            if (!r.takenAuras.empty())
                r.takenAuras += ',';
            r.takenAuras += std::to_string(eff->GetId()) + ':' + std::to_string(int32(eff->GetAmount()));
        }
    // The outcome is read from the packet's hit flags and victim state (the second `SendAttackStateUpdate` overload
    // leaves the core's own HitOutCome unset).
    if (info->TargetState == VICTIMSTATE_IS_IMMUNE) { r.outcome = "immune"; r.avoided = true; }
    else if (info->TargetState == VICTIMSTATE_EVADES) { r.outcome = "evade"; r.avoided = true; }
    else if (info->TargetState == VICTIMSTATE_DODGE) { r.outcome = "dodge"; r.avoided = true; }
    else if (info->TargetState == VICTIMSTATE_PARRY) { r.outcome = "parry"; r.avoided = true; }
    else if (info->HitInfo & HITINFO_MISS) { r.outcome = "miss"; r.avoided = true; }
    else if (info->HitInfo & HITINFO_CRITICALHIT) r.outcome = "crit";
    else if (info->HitInfo & HITINFO_CRUSHING) r.outcome = "crushing";
    else if (info->HitInfo & HITINFO_GLANCING) r.outcome = "glancing";
    else if (info->HitInfo & HITINFO_BLOCK) r.outcome = "block";
    if (!r.avoided)
    {
        r.original = info->OriginalDamage;
        r.damage = info->Damage;
        r.absorbed = info->Absorb;
        r.blocked = info->Blocked;
        r.resisted = info->Resist;
        // `Unit::AttackerStateUpdate` sends this packet before `DealMeleeDamage`: the victim's health is the pre-hit one.
        r.preHitHealth = victim->GetHealth();
        r.beforeHit = true;
    }
    EmitTaken(r);
}

void BotAI::NoteSpellTaken(SpellNonMeleeDamage const* log)
{
    if (log->Spell && log->Spell->IsAutoRepeatRangedSpell() && !log->periodicLog)
        NoteWhiteHitDone(log->attacker, log->target, RANGED_ATTACK, log->Spell->Id,
            log->blocked ? "block" : (log->HitInfo & SPELL_HIT_TYPE_CRIT) ? "crit" : "normal", log->originalDamage, log->absorb);
    Unit* const victim = log->target;
    if (!IsBotVictim(victim))
        return;
    TakenRow r;
    r.attacker = log->attacker;
    r.victim = victim;
    r.spell = log->Spell ? log->Spell->Id : 0;
    r.school = log->schoolMask;
    r.kind = DamageKind(log->periodicLog);
    r.outcome = log->blocked ? "block" : (log->HitInfo & SPELL_HIT_TYPE_CRIT) ? "crit" : "normal";
    r.original = log->originalDamage;
    r.damage = log->damage;
    r.absorbed = log->absorb;
    r.blocked = log->blocked;
    r.resisted = log->resist;
    r.preHitHealth = log->preHitHealth;
    EmitTaken(r);
}

void BotAI::NotePeriodicTaken(Unit* victim, SpellPeriodicAuraLogInfo const* info)
{
    if (!IsBotVictim(victim))
        return;
    AuraType const type = info->auraEff->GetAuraType();
    if (type != SPELL_AURA_PERIODIC_DAMAGE && type != SPELL_AURA_PERIODIC_DAMAGE_PERCENT && type != SPELL_AURA_PERIODIC_WEAPON_PERCENT_DAMAGE)
        return;
    TakenRow r;
    r.attacker = ObjectAccessor::GetUnit(*victim, info->auraEff->GetCasterGUID());
    r.victim = victim;
    r.spell = info->auraEff->GetId();
    r.school = info->auraEff->GetSpellInfo()->GetSchoolMask();
    r.kind = "periodic";
    r.outcome = info->critical ? "crit" : "normal";
    r.original = info->originalDamage;
    r.damage = info->damage;
    r.absorbed = info->absorb;
    r.resisted = info->resist;
    // `overDamage` is the tick's damage above the health it was dealt to (the log is built before the hit)
    if (info->overDamage)
        r.preHitHealth = info->damage > info->overDamage ? info->damage - info->overDamage : 1;
    EmitTaken(r);
}

void BotAI::NoteDamageShieldTaken(Unit* attacker, Unit* victim, SpellInfo const* spell, uint32 damage, uint32 original, uint32 absorbed, uint32 resisted)
{
    if (!IsBotVictim(victim))
        return;
    TakenRow r;
    r.attacker = attacker;
    r.victim = victim;
    r.spell = spell ? spell->Id : 0;
    r.school = spell ? uint32(spell->GetSchoolMask()) : uint32(SPELL_SCHOOL_MASK_NORMAL);
    r.kind = "spell";
    r.outcome = "damage_shield";
    r.original = original;
    r.damage = damage;
    r.absorbed = absorbed;
    r.resisted = resisted;
    r.preHitHealth = victim->GetHealth();
    r.beforeHit = true;
    EmitTaken(r);
}

void BotAI::NoteEnvironmentalTaken(Player* victim, uint32 damage, uint32 absorbed, uint32 resisted, uint32 healthRemoved)
{
    if (!IsBotVictim(victim))
        return;
    TakenRow r;
    r.attacker = nullptr;
    r.victim = victim;
    r.kind = "other";
    r.original = damage + absorbed + resisted;
    r.damage = healthRemoved;
    r.absorbed = absorbed;
    r.resisted = resisted;
    EmitTaken(r);
}

void BotAI::NoteDamageAvoided(Unit* attacker, Unit* victim, SpellInfo const* spell, char const* kind, char const* outcome)
{
    if (!IsBotVictim(victim))
        return;
    TakenRow r;
    r.attacker = attacker;
    r.victim = victim;
    r.spell = spell ? spell->Id : 0;
    r.school = spell ? uint32(spell->GetSchoolMask()) : uint32(SPELL_SCHOOL_MASK_NORMAL);
    r.kind = kind;
    r.outcome = outcome;
    r.avoided = true;
    EmitTaken(r);
}

void BotAI::NoteStaggerCleared(Unit* unit, uint32 spellId, double amount, double poolBefore, double poolAfter)
{
    if (!IsBotVictim(unit))
        return;
    BotEvent ev("Combat", "damage", "stagger_cleared");
    ev.Bot(unit->ToPlayer()).UInt("spell", spellId).UInt("amount", uint64(std::max(amount, 0.0)))
        .UInt("pool_before", uint64(std::max(poolBefore, 0.0))).UInt("pool_after", uint64(std::max(poolAfter, 0.0)));
    ev.Emit();
}

void BotAI::NoteEnvironmental(Player* bot, uint32 type, uint32 damage)
{
    if (!bot)
        return;
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
    {
        ai->_evEnvType = type;
        ai->_evEnvMs = getMSTime();
    }
    if (!sBotEventLog->Enabled())
        return;
    // One row per tick (drowning, fatigue, lava, fire, slime, fall); the store has one on-level (Bot.EventLog.Level >= 1).
    BotEvent ev("Combat", "death", "environmental");
    ev.Bot(bot).UInt("env_type", type).UInt("damage", damage).Real("hp", bot->GetHealthPct())
        .Bool("in_water", bot->IsInWater()).Bool("under_water", bot->IsUnderWater())
        .UInt("map", bot->GetMapId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
        .UInt("motion", uint32(bot->GetMotionMaster()->GetCurrentMovementGeneratorType()));
    if (type == DAMAGE_LAVA)
    {
        // Where the lava is, for the pathing diagnosis.
        LiquidData liquid;
        ZLiquidStatus const status = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ(), {}, &liquid, bot->GetCollisionHeight());
        ev.UInt("liquid_status", uint32(status)).Real("liquid_level", liquid.level).UInt("liquid_type", liquid.entry)
            .UInt("liquid_flags", uint32(liquid.type_flags.AsUnderlyingType()));
    }
    ev.Emit();
}

/// The corpse-recovery revives write `Combat.death.revived` themselves, after `OnBotResurrected`
/// has counted this death, so the row exists before a step failure on the third death logs the bot out.
void BotAI::WriteRevived(char const* how, float offsetYd, uint32 now, WorldLocation const* at)
{
    auto const ctx = sBotQuestMgr->GetCombatContext(me);
    BotEvent row("Combat", "death", "revived");
    row.Bot(me).Span(ctx.Attempt, ctx.Trip)
        .Str("how", how).UInt("dead_ms", _evDeadSinceMs ? now - _evDeadSinceMs : 0)
        .Real("offset_yd", offsetYd).Int("step", ctx.Step).UInt("deaths_at_step", ctx.DeathsAtStep)
        .UInt("offset_tried", _evOffsetTried).UInt("offset_not_clear", _evOffsetNotClear)
        .UInt("offset_no_floor", _evOffsetNoFloor).UInt("offset_no_walk", _evOffsetNoWalk);
    if (at)
        row.UInt("at_map", at->GetMapId()).Real("at_x", at->GetPositionX()).Real("at_y", at->GetPositionY()).Real("at_z", at->GetPositionZ());
    row.Emit();
    _evOffsetTried = _evOffsetNotClear = _evOffsetNoFloor = _evOffsetNoWalk = 0;
    _evWasDead = false;
    _evKill = EvKill();
    _evSpiritKill = EvKill();
    _evLethalGuid.Clear();
}

void BotAI::TrackCombat(uint32 now)
{
    // A death ends the bot's flight leg (the core stopped its spline, StopOnDeath): after the revive the next
    // move is planned fresh, never the old leg's target. Before the event-log gate - the leg state is not an event; once
    // per death (the leg is Done after it).
    if (!me->IsAlive())
        sBotTravelMgr->CancelFlightLeg(me, "death");
    if (!sBotEventLog->Enabled())
        return;

    auto const ctx = sBotQuestMgr->GetCombatContext(me);
    auto const flushEngage = [&]()
    {
        Unit* const first = !_evFirst.IsEmpty() ? ObjectAccessor::GetUnit(*me, _evFirst) : nullptr;
        _evEngageOpen = false;
        BotEvent("Combat", "rotation", "engage").Bot(me).Span(ctx.Attempt, ctx.Trip)
            .UInt("entry", first ? first->GetEntry() : 0).Str("guid", first ? first->GetGUID().ToString() : std::string())
            .Str("name", first ? first->GetName() : std::string()).Str("started_by", _evEngageBy)
            .Bool("talent_pending", _evTalentPending)
            .Real("distance", first ? me->GetDistance(first) : 0.0f).Real("bot_hp", _evHpFrom)
            .Real("target_hp", HealthPct(first)).Emit();
    };
    auto const endFight = [&](char const* result)
    {
        if (_evEngageOpen)
            flushEngage();
        uint32 kills = 0;
        for (EvVictim const& v : _evVictims)
            if (v.Dead)
                ++kills;
        BotEvent("Combat", "rotation", "fight_end").Bot(me).Span(ctx.Attempt, ctx.Trip)
            .UInt("ms", now - _evFightStartMs).UInt("kills", kills).Str("result", result)
            .Real("hp_from", _evHpFrom).Real("hp_to", me->IsAlive() ? HealthPct(me) : 0.0f)
            .UInt("entry", _evLastEntry).Emit();
        _evInCombat = false;
        _evVictims.clear();
        _evRetreatSeen = false;
    };

    // The death edge.
    if (!me->IsAlive())
    {
        if (!_evStarted)
        {
            // A session that starts on a dead bot: the previous session wrote `died`.
            _evStarted = true;
            _evWasDead = true;
            _evDeadSinceMs = now;
            return;
        }
        if (!_evWasDead)
        {
            _evWasDead = true;
            _evDeadSinceMs = now;
            // A fight that opened and killed the bot between two updates is still a fight.
            if (!_evInCombat && !_evLethalGuid.IsEmpty())
            {
                _evInCombat = true;
                _evFightStartMs = now;
                _evHpFrom = _evHpLast;
                _evVictims.clear();
                _evRetreatSeen = false;
                _evFirst = _evLethalGuid;
                _evEngageOpen = true;
                _evTalentPending = sBotTalentMgr->HasPendingChange(me);
                _evEngageBy = (_evBotEngageMs && _evBotEngageGuid == _evLethalGuid && getMSTimeDiff(_evBotEngageMs, now) <= 10000)
                    ? "bot" : "attacked";
                _evLastEntry = _evKill.KillerEntry;
            }
            if (_evInCombat)
                endFight("died");
            // A retreat still open at death closes before the death row.
            sBotQuestMgr->CloseRetreat(me, "died");
            // The pull plan re-plans for the death, also when a battle resurrection comes before its next tick.
            BotPullPlanOrders::NoteDeath(me);
            // The killer is what Unit::Kill saw (NoteKill), never a per-update sample.
            // A death by the Spirit of Redemption aura ending has no Unit::Kill; the absorbed hit's stash is its killer.
            bool const viaSpirit = !_evKill.Valid && _evSpiritKill.Valid;
            EvKill const& k = viaSpirit ? _evSpiritKill : _evKill;
            BotEvent("Combat", "death", "died").Bot(me).Span(ctx.Attempt, ctx.Trip)
                .Str("cause", k.Cause).UInt("env_type", k.EnvType)
                .UInt("killer_entry", k.KillerEntry).Str("killer_guid", k.KillerGuid).Str("killer_name", k.KillerName)
                .UInt("killer_level", k.KillerLevel).UInt("killer_raw_level", k.KillerRawLevel).UInt("killer_max_hp", k.KillerMaxHp)
                .UInt("bot_max_hp", k.Valid ? k.BotMaxHp : me->GetMaxHealth())
                .UInt("map", k.Valid ? k.Map : me->GetMapId()).Real("x", k.Valid ? k.X : me->GetPositionX())
                .Real("y", k.Valid ? k.Y : me->GetPositionY()).Real("z", k.Valid ? k.Z : me->GetPositionZ())
                .Bool("instance", k.Valid ? k.Instance : (me->GetMap() && me->GetMap()->IsDungeon()))
                .UInt("attackers", _evAttackersLast).Real("hp_before", viaSpirit ? _evSpiritHp : _evHpLast).Real("mana_before", _evManaLast)
                .Str("via", viaSpirit ? "spirit_of_redemption" : "kill").UInt("spirit_ms", viaSpirit ? getMSTimeDiff(_evSpiritMs, now) : 0)
                .Str("guide", ctx.Guide).Int("step", ctx.Step).UInt("quest_id", ctx.QuestId)
                .UInt("dungeon_map", me->GetMap() && me->GetMap()->IsDungeon() ? me->GetMapId() : 0).Emit();
        }
        return;
    }
    _evStarted = true;
    // A revive the bot did not do itself (the corpse-recovery revives write their own row).
    if (_evWasDead)
        WriteRevived("resurrected_by_player", 0.0f, now);

    // Last values sampled alive: the death row reads them.
    _evLethalGuid.Clear();     // seen alive: no death is pending
    if (_evKill.Valid)
        _evKill = EvKill();
    if (_evSpiritKill.Valid && !me->HasAuraType(SPELL_AURA_SPIRIT_OF_REDEMPTION))
        _evSpiritKill = EvKill();
    _evHpLast = HealthPct(me);
    _evManaLast = me->GetMaxPower(POWER_MANA) ? 100.0f * float(me->GetPower(POWER_MANA)) / float(me->GetMaxPower(POWER_MANA)) : 0.0f;
    uint32 attackers = 0;
    Unit* firstAttacker = nullptr;
    for (Unit* const a : me->getAttackers())
        if (a && a->IsAlive())
        {
            ++attackers;
            if (!firstAttacker || a->GetVictim() == me)
                if (!firstAttacker || firstAttacker->GetVictim() != me)
                    firstAttacker = a;
        }
    _evAttackersLast = attackers;

    bool const inCombat = me->IsInCombat();
    if (inCombat)
    {
        Unit* const victim = me->GetVictim();
        if (!_evInCombat)
        {
            _evFirst.Clear();
            _evInCombat = true;
            _evFightStartMs = now;
            _evHpFrom = HealthPct(me);
            _evKills = 0;
            _evVictims.clear();
            _evRetreatSeen = false;
            _evEngageOpen = true;
            _evTalentPending = sBotTalentMgr->HasPendingChange(me);
            _evEngageBy = "attacked";
        }
        auto const note = [&](Unit* u)
        {
            if (!u || u == me)
                return;
            for (EvVictim const& v : _evVictims)
                if (v.Guid == u->GetGUID())
                    return;
            if (_evVictims.size() < 32)
                _evVictims.push_back({ u->GetGUID(), u->GetEntry(), false });
        };
        note(victim);
        for (Unit* const a : me->getAttackers())
            note(a);
        if (_evEngageOpen && _evFirst.IsEmpty())
        {
            if (victim)
                _evFirst = victim->GetGUID();
            else if (firstAttacker)
                _evFirst = firstAttacker->GetGUID();
            else if (!_evVictims.empty())
                _evFirst = _evVictims.front().Guid;
        }
        // The engage row names the first unit the combat shows; it waits (up to 1.5 s) for one.
        if (_evEngageOpen && (!_evFirst.IsEmpty() || now - _evFightStartMs > 1500))
        {
            // The bot's own pull: `EngageTarget` / `ChaseForEngage` stamped a unit of this fight
            // within the 10 s before the fight opened.
            if (_evBotEngageMs && !_evBotEngageGuid.IsEmpty() && getMSTimeDiff(_evBotEngageMs, _evFightStartMs) <= 10000)
            {
                bool own = _evBotEngageGuid == _evFirst;
                for (EvVictim const& v : _evVictims)
                    own = own || v.Guid == _evBotEngageGuid;
                if (own)
                    _evEngageBy = "bot";
            }
            flushEngage();
        }
        if (victim)
            _evLastEntry = victim->GetEntry();
        else if (firstAttacker)
            _evLastEntry = firstAttacker->GetEntry();
        if (ctx.Retreating)
            _evRetreatSeen = true;
    }

    if (_evInCombat)
    {
        bool anyAlive = false;
        for (EvVictim& v : _evVictims)
        {
            if (v.Dead)
                continue;
            Unit* const u = ObjectAccessor::GetUnit(*me, v.Guid);
            if (u && !u->IsAlive())
                v.Dead = true;
            else if (u)
                anyAlive = true;
        }
        if (!inCombat)
        {
            uint32 kills = 0;
            for (EvVictim const& v : _evVictims)
                if (v.Dead)
                    ++kills;
            char const* result = "evade";
            if (_evRetreatSeen && anyAlive)
                result = "retreat";
            else if (kills > 0)
                result = "won";
            endFight(result);
        }
    }
}

void BotAI::UpdateSpacing(uint32 now)
{
    // Neither the de-stack step nor the caster's retreat moves a bot whose facing cast
    // holds its target in front (both walk it away from the target); the sweep runs once it ends.
    if (_faceHold.Active)
        return;

    if (now < _nextSpacingSweepMs)
        return;

    _nextSpacingSweepMs = now + BOT_SPACING_SWEEP_MS;

    // The run's first gather owns this member's movement (a
    // placer casting its Refreshment Table / Soulwell, a member walking to take
    // from one) - a step-aside would interrupt the cast or the walk.
    if (sBotDungeonMgr->ConjureOwnsMovement(me))
        return;

    // A member walking to or standing on its pre-pull spot is not stepped aside.
    if (sBotDungeonMgr->PrePullOwnsMovement(me))
        return;

    // A member holding its shelter from an instance hazard is not stepped aside out of it.
    if (sBotDungeonMgr->ShelterOwnsMovement(me))
        return;

    // A member waiting at a chained pull's stop point is not stepped aside from it.
    if (sBotDungeonMgr->ChainGatherOwnsMovement(me))
        return;

    // `quiet`: the framework's Bot.* keys are documented in `configs/bots.d/bots.conf`, a root-repo
    // file a slice must not write; reading quietly keeps the worldserver from flooding
    // "Missing name" until the canonical config carries the key.
    if (!sConfigMgr->GetBoolDefault("Bot.Spacing.Unstack", true, true))
        return;

    // (b) The caster's retreat: a ranged-posture member whose victim has walked
    // inside its band backs off instead of trading hits. Only while it is *already chasing* a
    // victim - a route walker is in POINT motion and is left alone - which is what gives a
    // *questing* caster the same stand-off the in-instance assist already gets from
    // `UpdateCombatPosture` (that one only runs for the assist).
    if (Unit* const victim = me->GetVictim())
    {
        // A caster below level 10 (the `Initial` pseudo-spec, which
        // `ResolveCombatPosture` now classifies by class) stands and casts when the mob
        // reaches it - the user's decision for the new engage - so the retreat stays
        // the real-specialization behaviour it was built and verified as.
        // Not while a facing cast holds the target in front - the retreat chase would walk
        // the bot straight away from it; the back-off resumes once the cast ends.
        // Nor in an instance group, where a ranged member stands where it is (`UpdateStandSpot`).
        if (ResolveCombatPosture(me) != CombatPosture::Melee
            && !(me->GetMap()->IsDungeon() && me->GetGroup())
            && !_faceHold.Active
            && !HoldsInitialSpecialization(me)
            && me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE
            && victim->GetVictim() == me
            && me->GetDistance(victim) < BOT_SPACING_MELEE_ON_CASTER_YARDS)
        {
            float const maxRange = PostureReach(me, ResolveCombatPosture(me));
            float const minRange = maxRange * BOT_COMBAT_BAND_MIN;
            // `ChaseAngle` is *relative to the victim's orientation*: `ChaseMovementGenerator`
            // resolves it as `target->ToAbsoluteAngle(angle->RelativeAngle)` (`ChaseMovementGenerator
            // .cpp:191`, and its arrival test uses `target->GetRelativeAngle(owner)`, `:50`), and
            // `Position::ToAbsoluteAngle(rel) = rel + orientation`. An absolute bearing here - what
            // this line carried - is therefore rotated by the mob's facing a second time, and with the
            // mob facing the bot (`victim->GetVictim() == me`) that sends it to the mirrored side
            // instead of backing it off along the side it already stands on. Every other slot in this
            // file is relative too (`BOT_FOLLOW_ANGLE`).
            float const bearing = victim->GetRelativeAngle(me) + std::cos(SpacingAngleForGuid(me->GetGUID())) * 0.6f;

            if (MayMove(MoveOwner::Stand, "spacing_chase") && !BotSteer::SteerBeyondHorizon(me, victim, "chase"))
                me->GetMotionMaster()->MoveChase(victim, ChaseRange(minRange, maxRange), ChaseAngle(bearing, float(M_PI_4)));
            _nextBandRetryMs = now + BOT_COMBAT_BAND_RETRY_MS;

            // One line per mob, not one per sweep.
            if (_kiteVictim != victim->GetGUID())
            {
                _kiteVictim = victim->GetGUID();
                // The trailing clause prints the geometry `.bots position` cannot read: the number
                // *demanded* of `ChaseAngle` (the core reads it relative to the mob's orientation),
                // the mob's own facing, and what the core's resolution makes of the two. A
                // `ChaseAngle` is resolved by `ChaseMovementGenerator` as
                // `target->ToAbsoluteAngle(angle->RelativeAngle)` (`ChaseMovementGenerator.cpp:191`)
                // and `Position::ToAbsoluteAngle(rel) = rel + orientation` (`Position.h:144-149`), so
                // the demanded number and the absolute bearing it becomes differ by exactly the mob's
                // orientation - which is the term an absolute-bearing demand adds a second time. The
                // bot's own relative angle is the same geometry with that facing removed.
                BotEvent("Combat", "spacing", "back_off").Bot(me).Span(sBotQuestMgr->GetCombatContext(me).Attempt, sBotQuestMgr->GetCombatContext(me).Trip)
                    .UInt("other_entry", victim->GetEntry()).Str("other_guid", victim->GetGUID().ToString())
                    .Real("distance", me->GetDistance(victim)).Real("min_yd", minRange).Real("max_yd", maxRange)
                    .Real("bearing", Position::NormalizeOrientation(bearing)).Real("mob_orientation", victim->GetOrientation())
                    .Real("absolute", Position::NormalizeOrientation(bearing + victim->GetOrientation()))
                    .Real("relative", victim->GetRelativeAngle(me)).Emit();
            }
        }
        else if (_kiteVictim != victim->GetGUID())
            _kiteVictim.Clear();
    }
    else
        _kiteVictim.Clear();

    // (a) The overlap step-aside: when another parked bot stands on essentially
    // one spot, the higher guid yields. Both bots must be *parked* - no victim, not casting, an
    // idle/follow motion - so this can never pull a bot off its quest route (a route walker is in
    // POINT motion) or out of a chase.
    // The framework's own roster is a shared team, and the auto-login pool is *not* grouped
    // (`characters.group_member` is empty for the pool), so a party-only search would
    // never see the second bot at a camp. Any other *bot* player on the same map counts - the
    // overlap is the same defect whether or not a group exists.
    std::list<Player*> nearby;
    me->GetPlayerListInGrid(nearby, BOT_SPACING_OVERLAP_YARDS + 0.5f, false);

    MovementGeneratorType const myMotion = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);

    if (_stintCount && now - _stintSinceMs > 60000)
        EndStepAsideStint(now);
    if (me->GetVictim() || me->HasUnitState(UNIT_STATE_CASTING))
    {
        EndStepAsideStint(now);
        return;
    }
    // `MAX_MOTION_TYPE` is what `MotionMaster` answers for an *empty* active slot - a bot that is
    // not moving at all is exactly the parked case this pass is for (a teleported, idle
    // bot reports it).
    if (myMotion != IDLE_MOTION_TYPE && myMotion != FOLLOW_MOTION_TYPE && myMotion != MAX_MOTION_TYPE)
    {
        EndStepAsideStint(now);
        return;
    }

    bool steppedAside = false;
    for (Player* const other : nearby)
    {
        if (!other || other == me || !other->IsInWorld())
            continue;
        if (IsRealPlayer(other))
            continue;
        if (other->GetGUID().GetCounter() >= me->GetGUID().GetCounter())
            continue;                       // the higher guid yields; a lower guid pushes this bot
        if (other->GetVictim() || other->HasUnitState(UNIT_STATE_CASTING))
            continue;
        // Two members of one party spread by their own spot pickers, not by this step.
        if (me->GetGroup() && me->GetGroup() == other->GetGroup())
            continue;
        // The centre distance, not `GetDistance` - that one subtracts both players'
        // combat reach (1.5 each) and clamps at 0, so the test fired up to 4.2 yd apart and
        // the 1.6 yd step never cleared it: the pair stepped again on every sweep.
        if (me->GetExactDist2d(other) > BOT_SPACING_OVERLAP_YARDS)
            continue;

        MovementGeneratorType const otherMotion = other->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (otherMotion != IDLE_MOTION_TYPE && otherMotion != FOLLOW_MOTION_TYPE
            && otherMotion != POINT_MOTION_TYPE && otherMotion != MAX_MOTION_TYPE)
            continue;

        // The point stays on the floor the bot stands on. The other bot's z resolved at a point 1.6 yd out
        // finds the surface far below when that point lies off a ledge (Shadowfang Keep, before Baron Ashbury: from
        // 87.0 at (-237.5, 2142.6) the point resolved to 73.78, the terrain under the keep, and the walk there was cut
        // at Cell Door 224816). A point whose floor is more than a step-up from the bot's own is refused; the other
        // side is tried, else the step is skipped.
        float myFloor = me->GetFloorZ();
        if (!(myFloor > INVALID_HEIGHT))
            myFloor = me->GetPositionZ();
        float const baseAngle = SpacingAngleForGuid(me->GetGUID());
        float x = 0.0f, y = 0.0f, z = 0.0f;
        float refusedZ = 0.0f;
        uint32 side = 0;
        bool onFloor = false;
        bool offMesh = false;
        dtNavMeshQuery const* const navQuery = BotSteer::NavQuery(me->GetMap(), me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY());
        for (; side < 2 && !onFloor; ++side)
        {
            float const angle = side ? Position::NormalizeOrientation(baseAngle + float(M_PI)) : baseAngle;
            x = other->GetPositionX() + std::cos(angle) * BOT_SPACING_STEP_YARDS;
            y = other->GetPositionY() + std::sin(angle) * BOT_SPACING_STEP_YARDS;
            z = other->GetPositionZ();
            me->UpdateGroundPositionZ(x, y, z);
            if (std::fabs(z - myFloor) <= BotSteer::SURFACE_STEP_UP_YD)
            {
                // The point must also be on the navmesh - a polygon within BOT_SPACING_MESH_2D_YD of it in
                // 2D and a step-up in z. A floor the client stands on that the mesh does not cover is a spot no path
                // leaves: from (4234.23,-5567.53,63.76) in Den of Nalorakk the follow never moves the bot again.
                onFloor = true;
                if (navQuery)
                {
                    BotSteer::PolyHit const hit = BotSteer::NearestPoly(navQuery, x, y, z, { BOT_SPACING_MESH_2D_YD },
                        BOT_SPACING_MESH_Z_YD);
                    onFloor = hit.Found && std::hypot(hit.X - x, hit.Y - y) <= BOT_SPACING_MESH_2D_YD
                        && std::fabs(hit.Z - z) <= BOT_SPACING_MESH_Z_YD;
                    if (!onFloor)
                        offMesh = true;
                }
            }
            if (!onFloor && !side)
                refusedZ = z;
        }
        if (!onFloor)
        {
            if (!_stepAsideRefusedMs || getMSTimeDiff(_stepAsideRefusedMs, now) >= 10000)
            {
                _stepAsideRefusedMs = now ? now : 1;
                auto const ctx = sBotQuestMgr->GetCombatContext(me);
                BotEvent("Combat", "spacing", "step_aside").Bot(me).Span(ctx.Attempt, ctx.Trip)
                    .Str("phase", "refused").UInt("other_entry", other->GetEntry()).Str("other_guid", other->GetGUID().ToString())
                    .Real("floor_z", myFloor).Real("point_z", refusedZ).Real("other_side_z", z).Bool("off_mesh", offMesh).Emit();
            }
            break;
        }
        if (side == 2)
        {
            auto const ctx = sBotQuestMgr->GetCombatContext(me);
            BotEvent("Combat", "spacing", "step_aside").Bot(me).Span(ctx.Attempt, ctx.Trip)
                .Str("phase", "flipped").UInt("other_entry", other->GetEntry()).Str("other_guid", other->GetGUID().ToString())
                .Real("floor_z", myFloor).Real("point_z", refusedZ).Real("x", x).Real("y", y).Real("z", z).Emit();
        }
        if (MayMove(MoveOwner::Stand, "spacing"))
            BotSteer::MoveTo(me, x, y, z, "spacing");

        // One start row per pair per stint, then one end row with the step-aside count.
        if (_stintCount && _stintOther != other->GetGUID())
            EndStepAsideStint(now);
        if (!_stintCount)
        {
            _stintOther = other->GetGUID();
            _stintOtherEntry = other->GetEntry();
            _stintSinceMs = now;
            _stintApart = me->GetExactDist2d(other);
            auto const ctx = sBotQuestMgr->GetCombatContext(me);
            BotEvent("Combat", "spacing", "step_aside").Bot(me).Span(ctx.Attempt, ctx.Trip)
                .Str("phase", "start").UInt("other_entry", other->GetEntry()).Str("other_guid", other->GetGUID().ToString())
                .Real("apart_yd", _stintApart).Real("x", x).Real("y", y).Real("z", z).Bool("mesh_checked", navQuery != nullptr).Emit();
        }
        ++_stintCount;
        steppedAside = true;
        break;
    }
    if (!steppedAside)
        EndStepAsideStint(now);
}

void BotAI::EndStepAsideStint(uint32 /*now*/)
{
    if (!_stintCount)
        return;
    auto const ctx = sBotQuestMgr->GetCombatContext(me);
    BotEvent("Combat", "spacing", "step_aside").Bot(me).Span(ctx.Attempt, ctx.Trip)
        .Str("phase", "end").UInt("other_entry", _stintOtherEntry).Str("other_guid", _stintOther.ToString())
        .Real("apart_yd", _stintApart).UInt("n", _stintCount).Emit();
    _stintCount = 0;
    _stintOther.Clear();
}

Player* BotAI::ResolveFollowTarget()
{
    Group* group = me->GetGroup();
    if (!group)
        return nullptr;

    // The human leash's *suspension* of this layer. `BotDungeonMgr`
    // holds its party for the real player inside the run who cannot follow: she
    // stands past `Bot.Dungeon.HumanLeashYards` behind the puller, the run calls
    // her back in party chat and waits `Bot.Dungeon.HumanLeashWaitSeconds` for her.
    // With the shipped `Bot.Follow.Enabled = 1` the first branch below hands that
    // *same person* out as everyone's anchor - she queued with the leader role, so
    // the fill crowns her the group's leader - and the layer walks the whole party,
    // the puller included, back onto her every tick. Every re-approach closes the
    // distance the leash measures and `ResetHumanLeash` clears the wait silently,
    // so nothing the leash does can ever accumulate and the run never pulls.
    //
    // While the hold lasts the layer is therefore *inert*: nobody is handed out as
    // an anchor, every member holds where it stands, and the leash's wait is free
    // to run out into its calls, its announcement, its grace and its departure -
    // which is exactly how the layer behaves with `Bot.Follow.Enabled = 0`, the
    // state the leash's arms run in. It is deliberately narrower
    // than "do not follow her": the anchor is withheld for the *whole party*,
    // because the party's own in-run rule is to walk behind the puller, and the
    // puller is the one standing still for her. Nothing outside a driven dungeon
    // run reaches this: `HumanLeashHolds` answers from the run's own leash state,
    // which only exists while `BotDungeonMgr` is driving the party's run.
    if (sBotDungeonMgr->HumanLeashHolds(me))
        return nullptr;

    // The run's puller walks the guide and follows nobody, whoever leads the
    // group: a real player in the run follows the puller (the human leash
    // measures the player from it), so a puller that walks back onto that player
    // between its guide moves undoes every walk while the player follows it, and
    // the run stands still.
    if (sBotDungeonMgr->IsMarchAnchor(me))
        return nullptr;

    ObjectGuid const leaderGuid = group->GetLeaderGUID();

    // The group's leader is the party's anchor whenever it is a real player: the
    // open-world `.bots goal <bot> leveling` setup and a dungeon party whose human
    // claimed the leader crown both walk behind that one person.
    if (leaderGuid != me->GetGUID())
        if (Player* leader = ObjectAccessor::FindConnectedPlayer(leaderGuid))
            if (IsRealPlayer(leader))
                return leader;

    // A *bot* wears the group's crown when nobody claimed it: `LFGQueue`'s
    // proposal picks its leader among the queue entries that carry
    // `PLAYER_ROLE_LEADER`, the fill's bots are the ones that do, and a real
    // client queues without the bit - so a filled party is led by a bot. The crown
    // is a bookkeeping fact, not a person to walk behind: a bot leader holds its
    // own position (`BotQuestMgr::HoldsRouteInInstance` freezes the route, and
    // this layer has nothing else to do), so every bot that chains onto it stands
    // still with it - the whole party inert and the human it was filled for
    // alone, which is the live Wailing Caverns run. Walk behind the party's real
    // player instead; the leader bot asks the same question and gets the same
    // answer, so it moves as well.
    for (GroupReference const& reference : group->GetMembers())
        if (Player* member = reference.GetSource())
            if (member != me && IsRealPlayer(member))
                return member;

    // Inside a dungeon run the party's march anchor is the
    // *puller* (the party's tank), not the group's own leader. An LFG fill crowns
    // a bot the leader, and a bot leader holds its own position - so every member
    // that chained onto it stood still and the party never entered the instance
    // (the live Wailing Caverns run). In a run the tank is the one that walks:
    // it is what the others follow, and it follows nobody itself
    // (`GetMarchAnchor` answers nullptr for it), which is exactly the state
    // `BotDungeonMgr` moves it out of.
    if (sBotDungeonMgr->IsDrivingRun(me))
        return sBotDungeonMgr->GetMarchAnchor(me);

    // No real player in the party at all (an all-bot dungeon party): its own
    // leader is still the one thing the party can hold on to, so everyone but
    // the leader follows it exactly as before.
    if (leaderGuid != me->GetGUID())
        return ObjectAccessor::FindConnectedPlayer(leaderGuid);

    return nullptr;
}

void BotAI::UpdateInstanceParty()
{
    // Who the bot follows is exactly the `Leveling` path's rule, so it is the
    // same resolution; only the *log* is specific, because a dungeon session has
    // to be readable in the server log without a client to look at the party
    // frame.
    Player* const anchor = ResolvePartyAnchor();

    // A member answers its target order every tick, before a mechanic below can consume the tick: the acknowledgement
    // and the damage report do not wait for the assist (`UpdatePartyAssist` reads the result).
    RunTargetOrder();

    // A party member also *fights* for the party. The assist
    // runs before the follow so that while the party is fighting the chase owns
    // the movement generator; the follow is re-issued (and re-resolves the
    // anchor) the tick the fight is over, so the bot always comes back to the
    // party it follows. The assist is the *party's* - a bot
    // whose own anchor resolution is nobody (the group's leader bot) fights too,
    // and the anchor is only the follow's business.
    //
    // A ground hazard or a front-arc spell being cast at the
    // bot outranks both. It is checked first and *consumes* the tick, so the
    // assist does not re-issue its chase over the escape path; the assist's own
    // target (`_assistTarget`) and the fight are left untouched, so the tick the
    // hazard is gone the assist resumes at once - the bot is never told to stop
    // fighting, only to stand somewhere else for as long as the mechanic lasts.
    // A soak of an encounter outranks the hazard escape: the soak's own cast is the area the member stands in.
    // Each per-bot mechanic holds the bot's feet (the movement owner) for every tick it lasts and gives them back the
    // tick it ends; a claim outlives its tick by MOVE_CLAIM_HOLD_MS, so the layers that run before it on the next tick
    // (the facing hold's restored chase) and after it on this one (the rotation's engage, the kick) are refused.
    uint32 const claimNow = getMSTime();
    auto mechanic = [&](MoveOwner owner, char const* caller, bool active)
    {
        if (active)
            ClaimMove(owner, caller, claimNow + MOVE_CLAIM_HOLD_MS);
        else
            ReleaseMove(owner);
        return active;
    };
    AckPositionOrders();
    AckTankOrders();
    // A member gathering into another's stack is placed as a soaker is.
    bool const soaking = UpdateEncounterSoak();
    bool const stacking = !soaking && UpdateEncounterStack();
    if (mechanic(MoveOwner::Soak, stacking ? "UpdateEncounterStack" : "UpdateEncounterSoak", soaking || stacking))
        return;

    if (mechanic(MoveOwner::Intercept, "UpdateEncounterIntercept", UpdateEncounterIntercept()))
        return;

    if (mechanic(MoveOwner::Arena, "UpdateEncounterArena", UpdateEncounterArena()))
        return;

    SampleEncounterStand();
    // The target of an encounter's walk-out cast leaves the raid before any other layer moves it.
    if (mechanic(MoveOwner::WalkOut, "UpdateEncounterWalkOut", UpdateEncounterWalkOut()))
        return;

    if (mechanic(MoveOwner::Hazard, "UpdateCombatHazardAvoidance", UpdateCombatHazardAvoidance()))
    {
        if (_carriedActive && _carriedHasSpot && !_carriedMoving && !_hazardAvoidActive && !sBotDungeonMgr->IsWipeRecovery(me))
            RefreshCarriedTarget(anchor);
        return;
    }

    // A run in wipe recovery has already told the party
    // to stop. The assist must not re-acquire a target - a bare `StopPartyAssist()`
    // holds for exactly one tick, and the next tick's pick would put the whole
    // party straight back on the pack they are dying to - and nobody may follow the
    // puller deeper in: `BotDungeonMgr::UpdateWipe` owns the movement while the
    // wipe lasts, and it is the *entrance* the party walks to, not the tank.
    if (sBotDungeonMgr->IsWipeRecovery(me))
    {
        StopPartyAssist("the run is in wipe recovery");
        StopFollow();
        return;
    }

    // While a nav-link hop owns the bot's movement, the follow
    // layer must not re-issue its own `MoveFollow` over the hop's spline - this
    // layer runs before the manager in the tick, and the manager re-emits the hop
    // after it. The far mouth is handed back to the follow the tick the hop ends.
    if (sBotDungeonMgr->IsCrossing(me))
        return;

    // A member walking to the party's Refreshment Table or
    // Soulwell to take from it, or a placer standing still to cast it - the
    // run's first gather owns its movement until the take / the place.
    if (sBotDungeonMgr->ConjureOwnsMovement(me))
        return;

    // During the countdown of a boss the guide walks into, the member stands on its pre-pull spot at the radius's edge.
    if (sBotDungeonMgr->PrePullOwnsMovement(me))
        return;

    // While the tank gathers a chained pull the member walks up the tank's trail to its wait point and fights only what
    // already fights the party.
    if (sBotDungeonMgr->ChainGatherOwnsMovement(me))
    {
        UpdateChainGatherAssist();
        return;
    }

    UpdateEncounterMarks();
    // The tank swap holds the feet only while it walks back into taunt range; the taunt itself moves nothing.
    _tankSwapWalked = false;
    bool const tankSwap = UpdateEncounterTankSwap();
    mechanic(MoveOwner::TankSwap, "UpdateEncounterTankSwap", tankSwap && _tankSwapWalked);
    if (tankSwap)
        return;

    bool const assisting = UpdatePartyAssist(anchor);
    // A member walking into (or holding) its shelter from an instance hazard does not follow the tank; it still
    // fights through the assist above.
    if (!assisting && sBotDungeonMgr->ShelterOwnsMovement(me))
        return;
    // A ranged member or healer with no target in an engaged encounter with a role stand keeps its stand: the follow
    // walks it after the tank across the room, and the stand walks it back the moment it takes a target again.
    if (!assisting && HoldEncounterStandUntargeted())
        return;
    if (!assisting)
    {
        // A follower whose anchor is far may *initiate* the
        // same hop the march does - only from a link mouth whose path to the
        // anchor is unreachable, and only when the anchor really is far, so a
        // member standing next to the puller never probes.
        // Or when the last stop pick found the follower's own path to the anchor cut (Shadowfang Keep's loft:
        // the anchor fights 9 yd away and 8.6 yd lower, under the loft, and the walk down is INCOMPLETE) - without it the
        // follower held the cut and was teleported instead of taking the ramp's link.
        bool const linkAsk = anchor && (_stopPathCut || me->GetDistance(anchor) > BOT_NAV_HOP_MIN_ANCHOR_YARDS);
        if (linkAsk
            && sBotDungeonMgr->TryNavLinkCross(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), "follow"))
        {
            _stopCutSinceMs = 0;
            return;
        }

        // A follower whose anchor stands where its own walk does not reach (the anchor crossed a `use` link,
        // the Den's Ethereal Pyre) walks to the near mouth of the link that ends nearer the anchor and crosses it there.
        if (linkAsk
            && sBotDungeonMgr->TryNavLinkApproach(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), "follow"))
        {
            _stopCutSinceMs = 0;
            return;
        }

        FollowPartyAnchor();
    }

    // The run's puller follows nobody - it is the one that
    // walks, and `BotDungeonMgr` moves it to the next pack. Its state is its own
    // so the log says which of the two "no anchor" cases is true, instead of
    // blaming a missing real player for it.
    //
    // While the run holds on its *human leash* the follow layer
    // is suspended and every member's anchor resolution is nobody (`anchor` above
    // is null for the whole party, the puller included) - the layer is inert for
    // exactly as long as the leash holds, which is the same state as
    // `Bot.Follow.Enabled = 0`. That case is its own state
    // and *says nothing here*: the run's line for it is written once per hold, by
    // `BotDungeonMgr::HoldHumanLeash`, and this log is per bot - five copies of one
    // run-level fact. It exists so that the two "no anchor" lines below cannot
    // blame the suspension on a missing real player (there is one: she is the
    // reason the layer is standing down).
    bool const suspended = sBotDungeonMgr->HumanLeashHolds(me);
    bool const puller = sBotDungeonMgr->IsMarchAnchor(me);
    int8 const partyState = suspended ? 3 : (anchor ? 1 : (puller ? 2 : 0));

    // The quad-state (nothing logged yet) is why this is not a plain bool: the
    // *first* tick in an instance must log the state as it is, including "no
    // member to follow" - an all-bot party has no human to walk behind, and that
    // is exactly the case a log has to name.
    if (_instancePartyState != partyState)
    {
        _instancePartyState = partyState;

        if (suspended)
        {
            // The leash's own line, once per hold (see above).
        }
        else if (anchor)
        {
            Group* group = me->GetGroup();
            char const* relation = (group && group->GetLeaderGUID() == anchor->GetGUID())
                ? "group_leader" : "real_player";
            EmitFollow("following", anchor, 0, 0, relation);
        }
        else if (puller)
        {
            EmitFollow("puller", nullptr, 0, 0, "run_puller");
        }
        else
        {
            Group* group = me->GetGroup();
            char const* why = !group ? "not_grouped"
                : (group->IsLeader(me->GetGUID()) ? "leads_without_real_player" : "no_real_player_on_map");
            EmitFollow("nobody", nullptr, 0, 0, why);
        }
    }
}

bool BotAI::IsPartyMate(Player const* member) const
{
    // A bot fights for the members of its own party it can reach: not itself,
    // on its own map, and alive (a corpse is attacked by nothing and fights
    // nothing, so it can be neither helped nor be the party's reference).
    return member && member != me && member->IsAlive() && member->GetMap() == me->GetMap();
}

bool BotAI::PartyHasTank() const
{
    Group* const group = me->GetGroup();
    if (!group || !me->GetMap()->IsDungeon())
        return false;

    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member != me && member->GetMap() == me->GetMap()
            && sBotLfgMgr->IsPartyTank(member))
            return true;
    return false;
}

bool BotAI::HasPartyMate() const
{
    Group* const group = me->GetGroup();
    if (!group)
        return false;

    for (GroupReference const& reference : group->GetMembers())
        if (IsPartyMate(reference.GetSource()))
            return true;

    return false;
}

bool BotAI::IsPartyFighter(Unit const* unit) const
{
    if (!unit || !unit->IsAlive() || unit->GetMap() != me->GetMap())
        return false;

    if (unit == me)
        return true;

    Group* const group = me->GetGroup();
    if (!group)
        return false;

    for (GroupReference const& reference : group->GetMembers())
        if (reference.GetSource() == unit)
            return true;

    return false;
}

bool BotAI::IsAssistTargetInReach(Unit* target)
{
    if (!target || !target->IsAlive())
        return false;

    // The same validity test every other attack in the framework uses (never a
    // friendly, never an unattackable, never a GM).
    if (!me->IsValidAttackTarget(target))
        return false;

    // A non-tank never takes a unit immune to every school (a boss under its encounter's shield, its adds the fight):
    // every cast at it misses. The tank keeps it, so the boss stays held where it stands.
    if (!sBotLfgMgr->IsPartyTank(me) && target->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL))
        return false;

    // A creature this bot dropped as unreachable and never engaged is left alone.
    if (HoldsUnreachable(me, target->GetGUID()))
        return false;

    // A tank or melee member never takes a unit deep in an engaged encounter's no-go disk (the well's pit) that it
    // cannot hit from outside the disk.
    if (ResolveCombatPosture(me) == CombatPosture::Melee && BotEncounter::MeleeUnreachableInNoGo(me, target))
        return false;

    // Nor a unit on a ledge over (or a floor under) the boss's that no walkable way joins to the boss's floor: the chase
    // to it climbs a slope the navmesh does not walk, and the way back to the boss detours round the ledge.
    if (ResolveCombatPosture(me) == CombatPosture::Melee && EncounterUnitOffBossFloor(target))
        return false;

    // So is a victim it left out of sight for another enemy, for a while.
    if (auto const blocked = _sightBlocked.find(target->GetGUID());
        blocked != _sightBlocked.end() && getMSTimeDiff(blocked->second, getMSTime()) < BOT_SIGHT_BLOCKED_FORGET_MS)
        return false;
    // And a target a melee damage dealer left for one that stands dry (`UpdateMeleeDrySpot`), for a while.
    if (target->GetGUID() == _meleeDryLeft && _meleeDryLeftUntilMs && getMSTime() < _meleeDryLeftUntilMs)
        return false;
    // And a walking add its stand found no spot for (`UpdateStandSpot`).
    if (auto const given = _standGivenBack.find(target->GetGUID());
        given != _standGivenBack.end() && getMSTimeDiff(given->second, getMSTime()) < BOT_STAND_GIVEN_BACK_MS)
        return false;

    Group* const group = me->GetGroup();
    if (!group || target->GetMap() != me->GetMap())
        return false;

    if (HealerDamageOutOfReach(target))
        return false;

    // The leash: an enemy that left the party behind is dropped, not followed.
    // It is measured from the nearest party member and not
    // from the follow anchor alone, because from the anchor it refused exactly
    // the fight the party is already in - a tank engaged 27 yards down the
    // corridor while the rest of the party still stands at the entrance.
    float const leash = sConfigMgr->GetFloatDefault("Bot.Assist.Leash", BOT_ASSIST_LEASH);
    if (leash <= 0.0f)
        return true;

    // An encounter's priority add is the party's fight wherever it walks (a Restless Amani crossing the room to the
    // Soulcoil Well is met before it gets there).
    if (BotEncounter::IsPriorityAddInCombat(target))
        return true;

    bool const instance = me->GetMap()->Instanceable();
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsAlive() || member->GetMap() != me->GetMap())
            continue;

        if (instance && member != me && member->GetDistance(me) > BOT_ASSIST_INSTANCE_MEMBER_SPAN)
            continue;

        if (member->GetDistance(target) <= leash)
            return true;
    }

    return false;
}

bool BotAI::IsPartyFighting(Unit* target)
{
    if (!target)
        return false;

    // The keep-rule is the party's too. From the anchor alone
    // a bot dropped the enemy the tank was holding the moment its own swing at
    // it ended - so it re-picked (and re-logged) a fight it was already in.
    Group* const group = me->GetGroup();
    if (!group)
        return false;

    // An encounter's priority add is the party's fight while it is in combat, also a passive one nobody hits yet.
    if (BotEncounter::IsPriorityAddInCombat(target))
        return true;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member->GetMap() != me->GetMap())
            continue;

        if (member->GetVictim() == target)
            return true;
        if (member->getAttackers().count(target))
            return true;
    }

    // A prison around a rooted member (`ResolveMemberPrison`) stays the party's fight until it dies, also while the
    // wait-for-attack window holds every swing at it.
    if (TempSummon const* const summon = target->IsAlive() ? target->ToTempSummon() : nullptr)
        if (Player* const summoner = ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()))
            if (summoner->GetGroup() == group && summoner->IsAlive()
                && (summoner->HasAuraType(SPELL_AURA_MOD_ROOT) || summoner->HasAuraType(SPELL_AURA_MOD_ROOT_2)))
                return true;

    return false;
}

namespace
{
    char const* const AssistIconNames[TARGET_ICONS_COUNT] = { "Star", "Circle", "Diamond", "Triangle", "Moon", "Square", "Cross", "Skull" };
    char const* const AssistIconReasons[TARGET_ICONS_COUNT] =
    {
        "it carries the party's Star mark", "it carries the party's Circle mark", "it carries the party's Diamond mark",
        "it carries the party's Triangle mark", "it carries the party's Moon mark", "it carries the party's Square mark",
        "it carries the party's Cross mark", "it carries the party's Skull mark"
    };

    /// An icon list config value: every digit 0-7 in order ("7 6").
    std::vector<uint8> ParseIconList(std::string const& text)
    {
        std::vector<uint8> icons;
        for (char c : text)
            if (c >= '0' && c <= '7')
                icons.push_back(uint8(c - '0'));
        return icons;
    }
}

std::vector<uint8> BotAI::AssistMarkList() const
{
    if (sBotLfgMgr->IsPartyTank(me))
        return ParseIconList(sConfigMgr->GetStringDefault("Bot.Assist.Marks.Tank", "7"));

    return ParseIconList(ResolveCombatPosture(me) == CombatPosture::Melee
        ? sConfigMgr->GetStringDefault("Bot.Assist.Marks.Melee", "7 6")
        : sConfigMgr->GetStringDefault("Bot.Assist.Marks.Ranged", "7 6"));
}

int BotAI::AssistIconOn(Unit const* unit) const
{
    Group const* const group = me->GetGroup();
    if (!group || !unit)
        return -1;

    for (uint8 i = 0; i < TARGET_ICONS_COUNT; ++i)
        if (group->GetTargetIcon(i) == unit->GetGUID())
            return i;
    return -1;
}

int BotAI::AssistMarkRank(Unit const* unit) const
{
    int const icon = AssistIconOn(unit);
    if (icon < 0)
        return INT_MAX;

    std::vector<uint8> const list = AssistMarkList();
    for (size_t i = 0; i < list.size(); ++i)
        if (list[i] == icon)
            return int(i);
    return INT_MAX;
}

bool BotAI::CarriesNoDamageMark(Unit const* unit) const
{
    int const icon = AssistIconOn(unit);
    if (icon < 0 || sBotLfgMgr->IsPartyTank(me))
        return false;

    for (uint8 noDamage : ParseIconList(sConfigMgr->GetStringDefault("Bot.Assist.Marks.NoDamage", "4")))
        if (noDamage == icon)
            return true;
    return false;
}

Unit* BotAI::PickMarkedTarget(uint8* iconOut)
{
    Group const* const group = me->GetGroup();
    if (!group)
        return nullptr;

    for (uint8 icon : AssistMarkList())
    {
        ObjectGuid const guid = group->GetTargetIcon(icon);
        if (guid.IsEmpty())
            continue;

        Unit* const unit = ObjectAccessor::GetUnit(*me, guid);
        if (unit && IsAssistTargetInReach(unit) && IsPartyFighting(unit))
        {
            if (iconOut)
                *iconOut = icon;
            return unit;
        }
    }
    return nullptr;
}

void BotAI::TankPlaceSkull(Unit* target)
{
    constexpr uint8 SKULL = 7;
    if (!target || !sBotLfgMgr->IsPartyTank(me) || !sConfigMgr->GetBoolDefault("Bot.Assist.Marks.TankPlaces", true))
        return;

    Group* const group = me->GetGroup();
    if (!group)
        return;

    uint32 const now = getMSTime();
    if (_tankMarkTryMs && getMSTimeDiff(_tankMarkTryMs, now) < 2000)
        return;
    _tankMarkTryMs = now;

    ObjectGuid const held = group->GetTargetIcon(SKULL);
    if (held == target->GetGUID())
        return;

    // A Skull on a live unit is never moved, fought or not: a human marks the next pack before its pull.
    if (!held.IsEmpty())
    {
        Unit* const holder = ObjectAccessor::GetUnit(*me, held);
        if (holder && holder->IsAlive())
            return;
    }

    // A unit that already carries another icon (a crowd-control mark) keeps it.
    if (AssistIconOn(target) >= 0)
        return;

    group->SetTargetIcon(SKULL, target->GetGUID(), me->GetGUID());
    BotEvent("Combat", "target", "mark").Bot(me).By("bot").UInt("icon", SKULL).Bool("cleared", false)
        .UInt("entry", target->GetEntry()).Str("target", target->GetName()).Str("icon_name", AssistIconNames[SKULL]).Emit();
}

bool BotAI::HealerDamageOutOfReach(Unit* target)
{
    // A ranged healer stands where it heals from (its healer spot, its heal band) and never walks to an enemy; an
    // enemy beyond its damage spells is one it only refuses casts at. A melee healer closes in like a melee dealer.
    if (!target || ResolveCombatPosture(me) != CombatPosture::Healer)
        return false;

    float range = 0.0f;
    ResolveEngageStandOff(me, nullptr, &range);
    if (range <= 0.0f)
        return false;

    // The kept target is let go only once out of its spell range; a new pick has to be a few yards inside it, so an
    // enemy at the edge does not flip the healer between two targets.
    constexpr float BOT_HEALER_DAMAGE_PICK_MARGIN_YD = 3.0f;
    float const pickRange = std::max(range - BOT_HEALER_DAMAGE_PICK_MARGIN_YD, 5.0f);
    float const distance = me->GetDistance(target);
    if (distance <= (target->GetGUID() == _assistTarget || target == me->GetVictim() ? range : pickRange))
        return false;

    // With no enemy of the party's fight in its reach, the healer keeps the party's target (its heals are its work).
    uint32 const now = getMSTime();
    if (!_healerReachScanMs || getMSTimeDiff(_healerReachScanMs, now) >= 500)
    {
        _healerReachScanMs = now ? now : 1;
        _healerReachHasEnemy = false;
        // An encounter's boss under its shield aura takes no damage: it is no enemy in the healer's reach.
        Creature* shieldBoss = nullptr;
        if (BotEncounter::Policy const* const encounter = BotEncounter::ActivePolicy(me, &shieldBoss);
            !encounter || !encounter->BossShieldAura || !shieldBoss || !shieldBoss->HasAura(encounter->BossShieldAura))
            shieldBoss = nullptr;
        for (Unit* const enemy : PartyFightEnemies(me))
            if (enemy != shieldBoss && enemy->IsAlive() && me->IsValidAttackTarget(enemy) && me->GetDistance(enemy) <= pickRange
                && !CarriesNoDamageMark(enemy) && me->IsWithinLOSInMap(enemy))
            {
                _healerReachHasEnemy = true;
                break;
            }
    }
    return _healerReachHasEnemy;
}

BotAI::AssistPick BotAI::ResolvePartyAssistTarget(Player* anchor, Unit* current)
{
    AssistPick pick;

    Group* const group = me->GetGroup();
    if (!group)
        return pick;

    // A member that holds an accepted target order of the instance controller damages its target (`RunTargetOrder`, run
    // by `UpdateInstanceParty` this tick); with none it picks as below.
    if (_targetOrder.Accepted)
    {
        Unit* const ordered = BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Hold ? nullptr
            : ObjectAccessor::GetUnit(*me, _targetOrder.Target);
        if (ordered && IsAssistTargetInReach(ordered))
        {
            pick.Target = ordered;
            pick.Aided = anchor ? anchor : me;
            pick.Reason = Trinity::StringFormat("the controller's {} order {}",
                BotOrder::TargetRoleName(BotOrder::TargetRole(_targetOrder.Role)), _targetOrder.Id);
            pick.Ordered = true;
            return pick;
        }
    }
    // A creature that targets nobody - a pull target that has not aggroed, or one the pull
    // gave up on - is not the party's fight while another creature is hitting a member. Assisting it
    // walked the party after it, the fight trailing behind (Shadowfang Keep: the healer and a rogue
    // walked 45 yd up the ramp after a Skull-marked, idle Corpse Eater while a Frantic Geist pack
    // hit the healer).
    int8 underAttack = -1;
    auto idleWhileHit = [&](Unit* unit)
    {
        if (!unit || ThreatVictimOf(unit) || BotEncounter::IsPriorityAddInCombat(unit))
            return false;
        if (underAttack < 0)
            underAttack = PartyMemberUnderAttack(me, unit) ? 1 : 0;
        return underAttack == 1;
    };

    // An encounter's priority add that stands still over no floor (risen from a pool, its bed far below) is the ranged's
    // kill: a melee dealer has no spot beside it and stays on the boss. A walking one (a Restless Amani crossing above the
    // cavern) reaches a floor.
    bool const meleeDealer = !sBotLfgMgr->IsPartyTank(me) && !sBotRotationMgr->IsPartyHealer(me)
        && ResolveCombatPosture(me) == CombatPosture::Melee;
    auto const addOverNoFloor = [&](Unit* unit)
    {
        if (!meleeDealer || !unit || !BotEncounter::IsPriorityAddInCombat(unit) || !unit->movespline->Finalized())
            return false;
        constexpr float AddFloorDropYards = 5.0f;
        float const floor = unit->GetMap()->GetHeight(unit->GetPhaseShift(), unit->GetPositionX(), unit->GetPositionY(),
            unit->GetPositionZ() + 1.0f, true, 50.0f);
        return floor < unit->GetPositionZ() - AddFloorDropYards;
    };

    auto considerVictim = [&](Player* member, char const* reason)
    {
        if (pick.Target || !IsPartyMate(member))
            return;

        Unit* const victim = member->GetVictim();
        if (!IsAssistTargetInReach(victim) || CarriesNoDamageMark(victim) || idleWhileHit(victim) || addOverNoFloor(victim))
            return;

        pick.Target = victim;
        pick.Aided = member;
        pick.Reason = reason;
    };

    // The in-instance party tank picks from its threat view. TrinityCore's threat lists
    // say which mob is hitting whom: the tank stays on its target until that target hits the tank,
    // then takes the next mob that does not (`ResolveTankThreatPick`). The old coverage sweep
    // counted a mob as covered once the tank had any threat on it, so one Shield Slam sent the tank
    // to the next mob 30 yd away and the healer's peel pulled it straight back.
    if (sBotLfgMgr->IsPartyTank(me))
    {
        uint8 shieldIcon = 0;
        if (Unit* const add = EncounterShieldedTankPick(&shieldIcon))
        {
            pick.Target = add;
            pick.Aided = anchor ? anchor : me;
            pick.Reason = shieldIcon == 0xFF ? std::string("a priority add no other tank holds while the boss is shielded")
                : std::string(AssistIconReasons[shieldIcon]) + " while the boss is shielded";
        }
        else
            pick = ResolveTankThreatPick(anchor, current);
    }

    // A damage dealer takes its share of the encounter's walking adds before any mark.
    if (!pick.Target && !sBotLfgMgr->IsPartyTank(me) && !sBotRotationMgr->IsPartyHealer(me))
        if (Unit* const add = EncounterSpreadPick())
        {
            pick.Target = add;
            pick.Aided = anchor ? anchor : me;
            bool const onAdd = add->GetTypeId() == TYPEID_UNIT && BotEncounter::PriorityRank(add->GetMapId(), add->GetEntry()) >= 0;
            pick.Reason = onAdd ? "its share of the encounter's adds" : "the boss: the encounter's walking adds have their dealers";
            pick.Spread = onAdd || _spreadRelease;
        }

    // A non-tank takes the first marked enemy of its role's icon list before the anchor's victim.
    if (!pick.Target && !sBotLfgMgr->IsPartyTank(me))
    {
        uint8 markIcon = 0;
        // A walking add under its magic barrier is shared out by `EncounterSpreadPick`: a melee or hunter dealer takes
        // only the one near it from there, never a marked one across the room, and a caster no marked one beyond its cast
        // reach.
        bool const caster = me->GetClass() != CLASS_HUNTER && ResolveCombatPosture(me) == CombatPosture::Ranged;
        auto const casterShare = [this, caster](Unit* unit)
        {
            return BotEncounter::IsWalkingSpreadAdd(unit) && !unit->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB).empty()
                && (!caster || me->GetExactDist(unit) - unit->GetCombatReach() > PostureReach(me, CombatPosture::Ranged) - 1.0f);
        };
        if (Unit* const marked = PickMarkedTarget(&markIcon); marked && !idleWhileHit(marked) && !casterShare(marked)
            && !addOverNoFloor(marked))
        {
            pick.Target = marked;
            pick.Aided = anchor ? anchor : me;
            pick.Reason = AssistIconReasons[markIcon];
        }
    }

    // For every other party role, retain the existing victim-first assist order.
    if (!pick.Target)
        considerVictim(anchor, "the anchor's victim");

    if (!pick.Target)
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!IsPartyMate(member) || !sBotLfgMgr->IsPartyTank(member))
                continue;
            considerVictim(member, "the party tank's victim");
        }

    if (!pick.Target)
        for (GroupReference const& reference : group->GetMembers())
            considerVictim(reference.GetSource(), "a party member's victim");

    if (!pick.Target)
    {
        // The nearest enemy attacking a member, the same self-defence the
        // rotation performs on its own, given a target the assist can keep and
        // leash. Nothing else is ever considered: no scan for a nearby enemy, so
        // an out-of-combat follower stays out of combat and never pulls.
        auto nearestAttacker = [&](Player* member, char const* reason)
        {
            AssistPick best;
            if (!member || !member->IsAlive() || member->GetMap() != me->GetMap())
                return best;

            float bestDistance = 0.0f;
            for (Unit* attacker : member->getAttackers())
            {
                if (!IsAssistTargetInReach(attacker) || CarriesNoDamageMark(attacker))
                    continue;

                float const distance = me->GetDistance(attacker);
                if (!best.Target || distance < bestDistance)
                {
                    best.Target = attacker;
                    best.Aided = member;
                    best.Reason = reason;
                    bestDistance = distance;
                }
            }

            return best;
        };

        // The tank's own attacker is the last incoming-aggro choice; an enemy
        // attacking the healer or another party member takes precedence above.
        if (sBotLfgMgr->IsPartyTank(me))
            pick = nearestAttacker(me, "it is attacking the tank itself");
        else
            pick = nearestAttacker(me, "it is attacking the bot itself");

        if (!pick.Target && anchor)
            pick = nearestAttacker(anchor, "it is attacking the anchor");

        if (!pick.Target)
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member == anchor)
                    continue;
                pick = nearestAttacker(member, "it is attacking a party member");
                if (pick.Target)
                    break;
            }
    }

    // A hostile summon whose summoner is a rooted party member is a prison around that member (Glacial Tomb 246591 in
    // Den of Nalorakk): it holds the member until it dies. It attacks nobody and leaves the party's combat when the
    // fight ends, so no step above picks it out of combat; the party breaks it.
    if (!pick.Target)
        pick = ResolveMemberPrison();

    return pick;
}

BotAI::AssistPick BotAI::ResolveMemberPrison()
{
    AssistPick pick;
    Group* const group = me->GetGroup();
    if (!group)
        return pick;

    float bestDistance = 0.0f;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsAlive() || !member->IsInWorld() || member->GetMap() != me->GetMap()
            || !(member->HasAuraType(SPELL_AURA_MOD_ROOT) || member->HasAuraType(SPELL_AURA_MOD_ROOT_2)))
            continue;

        struct PrisonCheck
        {
            Player* Member;
            bool operator()(Unit* unit) const
            {
                Creature* const creature = unit ? unit->ToCreature() : nullptr;
                TempSummon const* const summon = creature && creature->IsAlive() ? creature->ToTempSummon() : nullptr;
                return summon && summon->GetSummonerGUID() == Member->GetGUID() && !creature->IsControlledByPlayer();
            }
        } check{ member };
        std::vector<Unit*> found;
        Trinity::UnitListSearcher searcher(member->GetPhaseShift(), found, check);
        Cell::VisitAllObjects(member->GetPositionX(), member->GetPositionY(), member->GetMap(), searcher, BOT_MEMBER_PRISON_SEARCH_YARDS);

        for (Unit* prison : found)
        {
            if (!IsAssistTargetInReach(prison) || CarriesNoDamageMark(prison))
                continue;
            float const distance = me->GetDistance(prison);
            if (!pick.Target || distance < bestDistance)
            {
                pick.Target = prison;
                pick.Aided = member;
                pick.Reason = Trinity::StringFormat("it holds party member '{}' (a hostile summon of the rooted member)", member->GetName());
                bestDistance = distance;
            }
        }
    }
    return pick;
}

Unit* BotAI::ThreatVictimOf(Unit* mob)
{
    if (!mob)
        return nullptr;
    if (ThreatManager::CanHaveThreatList(mob))
        if (Unit* const victim = mob->GetThreatManager().GetCurrentVictim())
            return victim;
    return mob->GetVictim();
}

Player* BotAI::LooseVictim(Player* bot, Unit* mob)
{
    if (!bot || !mob || !mob->IsAlive())
        return nullptr;

    Unit* const victim = ThreatVictimOf(mob);
    Player* const member = victim ? victim->ToPlayer() : nullptr;
    if (!member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap())
        return nullptr;

    Group* const group = bot->GetGroup();
    if (!group || member->GetGroup() != group)
        return nullptr;

    // Another party tank holding the mob is the party's tanking, not a loose mob.
    if (sBotLfgMgr->IsPartyTank(member))
        return nullptr;

    return member;
}

std::vector<Unit*> BotAI::PartyFightEnemies(Player* bot)
{
    std::vector<Unit*> enemies;
    Group* const group = bot ? bot->GetGroup() : nullptr;
    if (!group)
        return enemies;

    // The same set `BotCombatMetrics` reads: every creature that has a party member on its threat
    // list. Collected first, so a later `GetCurrentVictim` cannot touch a list being walked.
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMap() != bot->GetMap())
            continue;

        for (auto const& entry : member->GetThreatManager().GetThreatenedByMeList())
        {
            Unit* const enemy = entry.second->GetOwner();
            if (!enemy || !enemy->IsAlive() || !enemy->IsInWorld() || enemy->GetMap() != bot->GetMap())
                continue;
            if (std::find(enemies.begin(), enemies.end(), enemy) == enemies.end())
                enemies.push_back(enemy);
        }
    }

    return enemies;
}

bool BotAI::PartyMemberUnderAttack(Player* bot, Unit const* except)
{
    Group* const group = bot ? bot->GetGroup() : nullptr;
    if (!group)
        return false;

    for (Unit* const mob : PartyFightEnemies(bot))
    {
        if (mob == except)
            continue;
        Unit* const victim = ThreatVictimOf(mob);
        Player* const member = victim ? victim->ToPlayer() : nullptr;
        if (member && member->IsAlive() && member->GetGroup() == group)
            return true;
    }
    return false;
}

BotAI::TankThreatEntry BotAI::ClassifyForTank(Unit* mob)
{
    TankThreatEntry entry;
    entry.Mob = mob;
    entry.Distance = me->GetDistance(mob);

    if (ThreatManager::CanHaveThreatList(mob))
    {
        ThreatManager& threat = mob->GetThreatManager();
        entry.MyThreat = threat.GetThreat(me);
        for (ThreatReference const* ref : threat.GetUnsortedThreatList())
        {
            float const amount = ref->GetThreat();
            Unit* const who = ref->GetVictim();
            if (amount > entry.TopThreat)
            {
                entry.TopThreat = amount;
                entry.TopHolder = who;
            }
            // Another party tank taking the mob is the party's tanking (the loose rule's own
            // exception), so its threat does not make the mob slip.
            Player const* const whoPlayer = who ? who->ToPlayer() : nullptr;
            if (who != me && IsPartyFighter(who) && !(whoPlayer && sBotLfgMgr->IsPartyTank(whoPlayer))
                && amount > entry.OtherTop)
                entry.OtherTop = amount;
        }
    }

    if (Player* const on = LooseVictim(me, mob))
    {
        entry.Hold = TankHold::Loose;
        entry.LooseOn = on;
        entry.OnHealer = sBotRotationMgr->IsPartyHealer(on);
    }
    else if (ThreatVictimOf(mob) == me && (entry.MyThreat <= 0.0f || entry.OtherTop >= 0.9f * entry.MyThreat))
        entry.Hold = TankHold::Slipping;
    else
        entry.Hold = TankHold::Held;

    return entry;
}

std::vector<BotAI::TankThreatEntry> BotAI::BuildTankThreatView()
{
    std::vector<TankThreatEntry> view;
    for (Unit* mob : PartyFightEnemies(me))
    {
        if (!IsAssistTargetInReach(mob) || CarriesNoDamageMark(mob))
            continue;
        view.push_back(ClassifyForTank(mob));
    }
    return view;
}

std::string BotAI::TankThreatRead(TankThreatEntry const& entry) const
{
    if (entry.TopThreat <= 0.0f)
        return Trinity::StringFormat("tank threat {:.0f}, no threat list read", entry.MyThreat);

    return Trinity::StringFormat("tank threat {:.0f} of top {:.0f} ('{}', {:.0f}%)", entry.MyThreat, entry.TopThreat,
        entry.TopHolder ? entry.TopHolder->GetName() : std::string("?"), 100.0f * entry.MyThreat / entry.TopThreat);
}

BotAI::AssistPick BotAI::ResolveTankThreatPick(Player* anchor, Unit* current)
{
    AssistPick pick;
    std::vector<TankThreatEntry> const view = BuildTankThreatView();

    TankThreatEntry currentEntry;
    TankThreatEntry const* cur = nullptr;
    if (current)
    {
        auto const it = std::find_if(view.begin(), view.end(), [&](TankThreatEntry const& e) { return e.Mob == current; });
        if (it != view.end())
            cur = &*it;
        else if (IsAssistTargetInReach(current))
        {
            currentEntry = ClassifyForTank(current);
            cur = &currentEntry;
        }
    }

    auto take = [&](TankThreatEntry const& entry, Player* aided, std::string const& reason)
    {
        pick.Target = entry.Mob;
        pick.Aided = aided ? aided : me;
        pick.Reason = reason + "; " + TankThreatRead(entry);
    };

    auto nearestLoose = [&](bool onHealer) -> TankThreatEntry const*
    {
        TankThreatEntry const* best = nullptr;
        for (TankThreatEntry const& entry : view)
            if (entry.Hold == TankHold::Loose && entry.OnHealer == onHealer && (!best || entry.Distance < best->Distance))
                best = &entry;
        return best;
    };

    TankThreatEntry const* const healerLoose = nearestLoose(true);

    // An encounter whose tanks the controller's tank lane runs (`BotTankOrders`): the tank keeps the bosses the lane holds
    // on it, the one on the tank first. Otherwise an unshielded encounter boss with a stand that is on this tank keeps
    // it: the tank's stand holds the boss there, and a loose add is the other tank's (a boss that follows its tank after
    // an add is dragged into the no-go disk).
    {
        Creature* nearestBoss = nullptr;
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &nearestBoss);
        if (policy && policy->TankEachBoss)
        {
            std::vector<BotOrder::Order> holds;
            if (BotControllerRef const controller = BotControllerRef::OfObject(me))
                holds = BotTankOrders::HoldsOf(*controller, me->GetGUID());
            Creature* held = nullptr;
            for (BotOrder::Order const& order : holds)
            {
                Creature* const boss = ObjectAccessor::GetCreature(*me, order.Target);
                if (!boss || !boss->IsAlive() || !IsAssistTargetInReach(boss))
                    continue;
                if (!held || (ThreatVictimOf(boss) == me && ThreatVictimOf(held) != me))
                    held = boss;
            }
            if (held)
            {
                TankThreatEntry const entry = ClassifyForTank(held);
                take(entry, me, "the tank lane holds the encounter boss on the tank");
                return pick;
            }
        }
        else if (policy && policy->Stand.BossYd > 0.0f)
            for (Creature* boss : BotEncounter::EngagedBosses(me, *policy))
            {
                if (!boss->IsAlive() || (policy->BossShieldAura && boss->HasAura(policy->BossShieldAura)) || !IsAssistTargetInReach(boss))
                    continue;
                if (ThreatVictimOf(boss) == me)
                {
                    TankThreatEntry const entry = ClassifyForTank(boss);
                    take(entry, me, "the encounter boss is on the tank, whose stand holds it");
                    return pick;
                }
            }
    }

    // A current target on the tank (held or slipping) that the melee gate has no allowed melee spot for
    // (`MeleeGateHolds` stands the tank out, the target inside an un-engaged boss's aggro radius) is never hit while the
    // tank keeps it: a tank facing a Shadowy Attendant 10.5 yd from Baron Silverlaine would stand while two
    // more Attendants in its melee reach shoot the party down. A fight enemy in the tank's melee reach takes it (the one
    // on the healer first, then the nearest); the gated one is picked again once nothing else is in reach.
    if (cur && cur->Hold != TankHold::Loose && _meleeGateHeld && _meleeGateTarget == cur->Mob->GetGUID()
        && !me->IsWithinMeleeRange(cur->Mob))
    {
        TankThreatEntry const* reachable = nullptr;
        for (TankThreatEntry const& entry : view)
        {
            if (entry.Mob == cur->Mob || !me->IsWithinMeleeRange(entry.Mob))
                continue;
            bool const better = !reachable || (entry.Hold == TankHold::Loose && entry.OnHealer)
                > (reachable->Hold == TankHold::Loose && reachable->OnHealer)
                || ((entry.Hold == TankHold::Loose && entry.OnHealer) == (reachable->Hold == TankHold::Loose && reachable->OnHealer)
                    && entry.Distance < reachable->Distance);
            if (better)
                reachable = &entry;
        }
        if (reachable)
        {
            take(*reachable, reachable->Hold == TankHold::Loose ? reachable->LooseOn : me, Trinity::StringFormat(
                "it is in melee reach, over the current target '{}' the melee gate stands out for (no allowed melee spot)",
                cur->Mob->GetName()));
            return pick;
        }
    }

    // The stay rule: a current target that is not hitting the tank keeps it. The one exception is a
    // target loose on a damage dealer while another mob is loose on the healer.
    if (cur && cur->Hold == TankHold::Loose)
    {
        if (!cur->OnHealer && healerLoose && healerLoose->Mob != cur->Mob)
            take(*healerLoose, healerLoose->LooseOn, Trinity::StringFormat(
                "it is hitting the party healer '{}' (loose), over the current target loose on '{}'",
                healerLoose->LooseOn->GetName(), cur->LooseOn->GetName()));
        else
            take(*cur, cur->LooseOn, Trinity::StringFormat("it is still hitting '{}' (loose)", cur->LooseOn->GetName()));
        return pick;
    }

    // A slipping current target is not secured yet either: a taunt forces it onto the tank with no
    // threat lead, and leaving it then hands it straight back to the member it came from, which the
    // tank re-picks a second later (live: 'Vicious Thug' taunted, left for a 'Riverpaw Poacher',
    // re-picked 1 s later). It keeps the tank until it is held; only a mob loose on the healer
    // takes the tank off it.
    if (cur && cur->Hold == TankHold::Slipping)
    {
        auto share = [](TankThreatEntry const& entry)
        {
            return entry.MyThreat > 0.0f ? entry.OtherTop / entry.MyThreat : 99.99f;
        };
        if (healerLoose)
            take(*healerLoose, healerLoose->LooseOn, Trinity::StringFormat(
                "it is hitting the party healer '{}' (loose), over the current target slipping", healerLoose->LooseOn->GetName()));
        else
            take(*cur, me, Trinity::StringFormat("it is hitting the tank but still slipping (another member holds {:.0f}% of the tank's threat)",
                100.0f * share(*cur)));
        return pick;
    }

    // The current target hits the tank (held), or there is none: the next pick.
    if (healerLoose)
    {
        take(*healerLoose, healerLoose->LooseOn, Trinity::StringFormat("it is hitting the party healer '{}' (loose)",
            healerLoose->LooseOn->GetName()));
        return pick;
    }

    if (TankThreatEntry const* const otherLoose = nearestLoose(false))
    {
        take(*otherLoose, otherLoose->LooseOn, Trinity::StringFormat("it is hitting party member '{}' (loose)",
            otherLoose->LooseOn->GetName()));
        return pick;
    }

    // Slipping: the one with the smallest margin - another member's top threat as the largest share
    // of the tank's. A held current target is only left for a mob another member really threatens
    // to take (its threat read is above 0): two mobs on the tank with empty threat lists (evading
    // after a wipe, 'no threat list read') flicker between held and slipping every tick, and
    // following that flicker was a live Looter <-> Slayer A->B->A->B in 4 s.
    auto share = [](TankThreatEntry const& entry)
    {
        return entry.MyThreat > 0.0f ? entry.OtherTop / entry.MyThreat : 99.99f;
    };
    TankThreatEntry const* slipping = nullptr;
    for (TankThreatEntry const& entry : view)
        if (entry.Hold == TankHold::Slipping && (!cur || entry.OtherTop > 0.0f)
            && (!slipping || share(entry) > share(*slipping)))
            slipping = &entry;
    if (slipping)
    {
        take(*slipping, me, Trinity::StringFormat("it is hitting the tank but slipping (another member holds {:.0f}% of the tank's threat)",
            100.0f * share(*slipping)));
        return pick;
    }

    if (cur && cur->Hold == TankHold::Held)
    {
        take(*cur, me, "it is hitting the tank (held)");
        return pick;
    }

    if (uint8 markIcon = 0; Unit* const marked = PickMarkedTarget(&markIcon))
    {
        auto const it = std::find_if(view.begin(), view.end(), [&](TankThreatEntry const& e) { return e.Mob == marked; });
        TankThreatEntry const entry = it != view.end() ? *it : ClassifyForTank(marked);
        take(entry, anchor, AssistIconReasons[markIcon]);
        return pick;
    }

    // The nearest attacker: a mob hitting the tank first, then the nearest mob of the party's fight.
    TankThreatEntry const* nearest = nullptr;
    TankThreatEntry const* nearestOnMe = nullptr;
    for (TankThreatEntry const& entry : view)
    {
        if (!nearest || entry.Distance < nearest->Distance)
            nearest = &entry;
        if (ThreatVictimOf(entry.Mob) == me && (!nearestOnMe || entry.Distance < nearestOnMe->Distance))
            nearestOnMe = &entry;
    }
    if (nearestOnMe)
        take(*nearestOnMe, me, "it is attacking the tank itself (held)");
    else if (nearest)
        take(*nearest, me, "it is the nearest enemy of the party's fight");

    return pick;
}

Unit* BotAI::TankThreatPick(Player* bot)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai || !sBotLfgMgr->IsPartyTank(bot))
        return nullptr;
    return ai->ResolveTankThreatPick(nullptr, nullptr).Target;
}

Player* BotAI::ResolveThreatReference(Unit* target)
{
    if (!target || !ThreatManager::CanHaveThreatList(target))
        return nullptr;

    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;

    ThreatManager& threat = target->GetThreatManager();

    // The reference is whoever the enemy's threat list actually holds: the party's **top threat** on
    // it (a healer never - see below), with the tank preferred on a tie. The engaged
    // tank is not the reference: "engaged" includes `GetVictim() == target`, and a **taunt**
    // satisfies that for its whole duration while the tank may hold almost no threat, which would
    // hold the damage dealers far under the tank's threat while the mob kills the healer. Threat is
    // what decides aggro once a taunt's force ends, so the top threat is the honest answer.
    //
    // The test is `IsPartyFighter`, not `IsPartyMate`. The tank itself has to be
    // visible *here*, or the one bot that may never be held is held against whoever out-threatens it:
    // `IsPartyMate` is "another member I can help" and skips `me`, so a prot warrior's own read would fall
    // through to the top-threat member and hold its swing under a rogue's threat. `IsPartyFighter` is the ceiling's own definition of "the party" (`IsPartyMate` plus
    // this bot).
    //
    // The follow anchor is *not* a ceiling reference of its own. The party rule - a follower
    // that walks behind a human may not out-threaten her - is enforced while she still *holds* the
    // enemy (she is the top threat then), and once a follower has taken the enemy from her, holding
    // that follower would only freeze the party. An anchor with no threat read on the enemy at all is
    // still the reference for the wait-for-attack grace (`AssistHoldsForThreat`), which is the one
    // thing it is needed for that no threat read can supply.
    //
    // A *healer* is never the reference: its threat is a product of its healing, not a line a damage
    // dealer should stay under, and riding it leaves the mob eating the healer alive (the healer would be both the
    // reference *and* told to stop swinging). mod-playerbots' own `ThreatValue` reads the highest *tank's* threat and answers "no
    // constraint" when no tank holds the mob; returning nullptr is that same answer - an enemy on the
    // healer is one to kill, not one to preserve.
    Player* best = nullptr;
    float bestThreat = 0.0f;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!IsPartyFighter(member))
            continue;
        if (sBotRotationMgr->IsPartyHealer(member))
            continue;

        float const memberThreat = threat.GetThreat(member);
        bool const tankWinsTie = memberThreat > 0.0f && memberThreat == bestThreat
            && sBotLfgMgr->IsPartyTank(member) && !(best && sBotLfgMgr->IsPartyTank(best));

        if (memberThreat > bestThreat || tankWinsTie)
        {
            best = member;
            bestThreat = memberThreat;
        }
    }

    return best;
}

Player* BotAI::ResolveInstanceTank(Unit* target) const
{
    // Only a non-tank in an instance has the party tank as its ceiling reference.
    if (!target || !me->GetMap()->IsDungeon() || sBotLfgMgr->IsPartyTank(me))
        return nullptr;

    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;

    // A living party tank on this map; with two, the one with more threat on the enemy.
    Player* best = nullptr;
    float bestThreat = -1.0f;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!IsPartyMate(member) || !sBotLfgMgr->IsPartyTank(member))
            continue;

        float const memberThreat = ThreatManager::CanHaveThreatList(target)
            ? target->GetThreatManager().GetThreat(member) : 0.0f;
        if (memberThreat > bestThreat)
        {
            best = member;
            bestThreat = memberThreat;
        }
    }

    return best;
}

bool BotAI::AssistHoldsForThreat(Unit* target, Player* anchor)
{
    // The threat discipline is the *strategy's* now, cached
    // from `bot_rotation_strategies` at startup. Every column is optional, and an unset one
    // keeps meaning the `Bot.Assist.*` config key - so the conf still documents
    // the default the native strategy plays and a strategy overrules it only
    // where it decided to.
    BotStrategyPolicy const* const policy = sBotRotationMgr->ResolvePolicy(me);

    // The designated tank must build threat on *every* enemy in the pull. Its
    // own AoE may put it on an enemy before the healer has any threat there;
    // comparing that splash threat to a healer's threat on a different target
    // incorrectly parks the tank at exactly the moment it needs to gather mobs.
    // A strategy that wants the tank held too says so (`hold_tank_swing`).
    if (sBotLfgMgr->IsPartyTank(me) && !(policy && policy->HoldTankSwing))
    {
        _assistThreatHold = false;
        return false;
    }

    // A melee healer (Holy Paladin, Mistweaver) is not held either. Its threat is mostly its heals',
    // which no hold stops; its melee rows are the filler between heals, and a mob that turns on it is the tank's
    // to taunt back (held under the tank's threat it would stand without a victim for the pull).
    if (IsMeleeHealer(me))
    {
        _assistThreatHold = false;
        return false;
    }

    // Nor on an add that holds its ground (a Spawn of Vexhul spitting from the venom): taking it from the tank turns no
    // blow on anyone out of its reach, and the raid kills it without minding its threat.
    if (Creature* const creature = target->ToCreature())
        if (HoldsItsGround(creature) && !creature->IsDungeonBoss() && !creature->isWorldBoss() && !creature->IsWithinMeleeRange(me))
        {
            _assistThreatHold = false;
            return false;
        }

    bool const wasHolding = _assistThreatHold;
    bool hold = false;

    // What to log with the decision: the read that produced it.
    float mine = 0.0f;      // this bot's threat on the enemy it is judging
    float hers = 0.0f;      // the reference's threat on that same enemy
    float share = 0.0f;     // mine / hers
    float ceiling = 0.0f;   // the ceiling that was applied
    uint32 enemies = 1;     // enemies of the party's fight this bot is engaged with
    bool waiting = false;   // holding on the wait-for-attack window, not on a share

    // The ceiling is measured against the member the party's
    // *fight* is held by - its tank - not against the member this bot walks
    // behind. Only a creature carries a threat list
    // (`ThreatManager::CanHaveThreatList`), so an enemy player (a battleground,
    // not an instance) cannot be read here at all. A read that cannot be made
    // must not invent a hold: the whole point of the ceiling is the read.
    bool const readable = ThreatManager::CanHaveThreatList(target);

    // Who the enemy must keep. A bot that *is* that member does not hold its own
    // swing: the enemy's own threat holder is never told to stop swinging -
    // the tank is the last one that may be left standing still.
    //
    // In an instance with a living party tank on the map, a non-tank's reference is that
    // tank, not the enemy's top threat (`ResolveThreatReference`'s rule, which stays the
    // reference everywhere else). A damage dealer on top of a mob the tank holds is held under the
    // tank's threat too - there is no `mineIsTheFight` bypass in this case: a damage dealer that keeps
    // swinging because it already out-threatens the tank takes the mob back the moment the tank's
    // taunt ends. The tank's wait-for-attack window and the "the mob is held by the tank" test
    // (`heldByReference`) below are unchanged, so a mob on the healer or on the damage dealer itself
    // is still not held against the tank's threat.
    Player* const instanceTank = readable ? ResolveInstanceTank(target) : nullptr;
    Player* reference = instanceTank ? instanceTank : (readable ? ResolveThreatReference(target) : nullptr);
    bool const mineIsTheFight = !instanceTank && reference == me;
    if (mineIsTheFight)
        reference = nullptr;

    Unit* readAgainst = nullptr;
    if (readable && !mineIsTheFight)
    {
        if (reference)
            readAgainst = reference;
        else if (anchor && IsRealPlayer(anchor))
            // Nobody in the party has produced any threat on it yet: this is the
            // reference's `wait for attack` - do not open on a target the human
            // has only just engaged. Only a real player's anchor carries it, as
            // before (`WaitForAttackStrategy::ShouldWait` -> `HasGameClientMaster`).
            readAgainst = anchor;
    }

    // An engaged encounter's boss and its priority adds (the Echoes of Jawae, the Restless Amani) are the raid's kill
    // targets, each held by its own tank or by nobody: the pack rules - the wait for the tank's first hit and the share
    // over several enemies at once - do not hold a damage dealer off them. The single-target ceiling still does.
    bool encounterKill = readable && BotEncounter::IsPriorityAddInCombat(target);
    if (!encounterKill && readable)
        if (BotEncounter::Policy const* const encounter = BotEncounter::ActivePolicy(me))
            if (Creature const* const creature = target->ToCreature())
                encounterKill = std::find(encounter->BossEntries.begin(), encounter->BossEntries.end(), creature->GetEntry())
                    != encounter->BossEntries.end();

    if (readAgainst)
    {
        mine = target->GetThreatManager().GetThreat(me);
        hers = target->GetThreatManager().GetThreat(readAgainst);

        if (hers <= 0.0f)
        {
            // The reference has produced no threat on this enemy yet: she pulled
            // it and has not landed a hit, or the mob is on her while she
            // fights something else. This is the reference's `wait for
            // attack` - the follower does not open on a target the party has
            // only just engaged - and it is bounded by the configured window so
            // a human who never fights cannot leave the party idle.
            //
            // The window is *not* held while the enemy is
            // already attacking a member. The grace is for a pull, and an enemy
            // that is on somebody is not a pull - the live report is exactly
            // this case ("when i get attacked ... two of the other bots simply
            // stand around").
            uint32 const waitMs = policy && policy->WaitForAttackMs
                ? uint32(std::max(0, *policy->WaitForAttackMs))
                : uint32(sConfigMgr->GetIntDefault("Bot.Assist.WaitForAttack", BOT_ASSIST_WAIT_FOR_ATTACK_MS));
            bool const enemyOnTheParty = IsPartyFighter(target->GetVictim());
            hold = waitMs > 0 && _assistTargetSinceMs
                && getMSTimeDiff(_assistTargetSinceMs, getMSTime()) < waitMs
                && !enemyOnTheParty && !encounterKill;
            waiting = hold;
            ceiling = 0.0f;
        }
        else
        {
            float const single = policy && policy->ThreatCeiling
                ? *policy->ThreatCeiling
                : sConfigMgr->GetFloatDefault("Bot.Assist.ThreatCeiling", BOT_ASSIST_THREAT_CEILING);
            float const aoe = policy && policy->ThreatCeilingAoe
                ? *policy->ThreatCeilingAoe
                : sConfigMgr->GetFloatDefault("Bot.Assist.ThreatCeilingAoe", BOT_ASSIST_THREAT_CEILING_AOE);

            // The worst share of the reference's threat this bot has reached,
            // over the enemies of the party's fight that it is engaged with
            // (its own threat list) - the reference's `"threat"` value with
            // the `"aoe"` qualifier, which takes the worst ratio over the
            // bot's attackers for the AoE case rather than looking at the
            // current target alone. An enemy the reference has no threat on is
            // not part of a share measured against it and is skipped, so a
            // pack the bot opened on its own can never hold its main fight.
            float worst = 0.0f;
            float worstMine = 0.0f;
            float worstHers = 0.0f;
            Unit* worstEnemy = nullptr;
            uint32 shared = 0;

            // **The ceiling protects an enemy the reference *holds*.** When the reference is the party's
            // tank and the enemy is on somebody else - the healer it is about to kill, a damage dealer -
            // the tank does not hold it yet, and holding the others under its (here near-zero) threat is
            // what let a mob eat the healer while both damage dealers stood at thousands of percent of the tank's threat.
            // mod-playerbots states the same rule numerically (`ThreatValue` is a percentage
            // of the *highest tank's* threat and answers "no constraint" when the tank has none) and
            // Voidspark keys its whole tank side on `untaunted_enemy()`; ours reads the mob's own answer
            // (`GetVictim()`), which is what "who holds aggro" means.
            Player* const referencePlayer = readAgainst->ToPlayer();
            bool const referenceIsTank = referencePlayer && sBotLfgMgr->IsPartyTank(referencePlayer);
            auto heldByReference = [&](Unit* enemy)
            {
                return !referenceIsTank || (enemy && enemy->GetVictim() == readAgainst);
            };

            // An enemy the bot cannot attack (an encounter add that chases the player it fixates, with no threat
            // to win) is not a fight the bot's damage can take from the tank: its threat share holds nothing.
            auto consider = [&](Unit* enemy)
            {
                if (!enemy || !enemy->IsAlive() || !ThreatManager::CanHaveThreatList(enemy))
                    return;
                if (enemy != target && !me->IsValidAttackTarget(enemy))
                    return;
                if (!heldByReference(enemy))
                    return;

                float const enemyHers = enemy->GetThreatManager().GetThreat(readAgainst);
                if (enemyHers <= 0.0f)
                    return;

                float const enemyMine = enemy->GetThreatManager().GetThreat(me);
                ++shared;

                float const enemyShare = enemyMine / enemyHers;
                if (enemyShare > worst)
                {
                    worst = enemyShare;
                    worstMine = enemyMine;
                    worstHers = enemyHers;
                    worstEnemy = enemy;
                }
            };

            consider(target);
            for (auto const& entry : me->GetThreatManager().GetThreatenedByMeList())
                if (Creature* owner = entry.second->GetOwner(); owner != target)
                    consider(owner);

            enemies = shared;

            float const targetShare = mine / hers;
            bool const overSingle = single > 0.0f && targetShare >= single && heldByReference(target);

            // The AoE case is several enemies of the party's fight at once:
            // the reference holds a dps to 50% there whatever its share of the
            // single target is, because a mob peeled off the pull with AoE is
            // the same rip.
            bool const overAoe = !encounterKill && aoe > 0.0f && shared > 1 && worst >= aoe;

            hold = overSingle || overAoe;
            if (overAoe)
            {
                ceiling = aoe;
                mine = worstMine;
                hers = worstHers;
                share = worst;
                // Report the enemy the AoE hold came from, not the target.
                if (worstEnemy)
                    target = worstEnemy;
            }
            else
            {
                ceiling = single;
                share = targetShare;
            }
        }
    }

    _assistThreatHold = hold;

    // The transition is the evidence: the read, the ceiling, and who the enemy
    // is actually attacking (`GetCurrentVictim` is the mob's own answer to "who
    // holds aggro", not a guess from the numbers). A hold that lasts re-states
    // itself too: a bot that stops
    // swinging is what "the bot just stands there" looks like from the outside,
    // and the rotation has nothing to fall back on while it is held.
    bool const relog = hold && (!wasHolding
        || getMSTimeDiff(_assistHoldLogMs, getMSTime()) >= BOT_ASSIST_HOLD_RELOG_MS);
    if (relog)
        _assistHoldLogMs = getMSTime();

    if (hold != wasHolding || relog)
    {
        Unit* const holder = readable ? target->GetThreatManager().GetCurrentVictim() : nullptr;
        std::string const who = holder ? holder->GetName() : std::string("nobody");
        std::string const against = readAgainst ? readAgainst->GetName()
            : (anchor ? anchor->GetName() : std::string("nobody"));

        if (mineIsTheFight)
            BotEvent("Combat", "target", "threat_hold").Bot(me).Str("what", "resume_holding_enemy").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Str("holder", who).Emit();
        else if (waiting)
            BotEvent("Combat", "target", "threat_hold").Bot(me).Str("what", "hold_no_threat").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Str("against", against).Real("mine", mine)
                .Int("wait_ms", sConfigMgr->GetIntDefault("Bot.Assist.WaitForAttack", BOT_ASSIST_WAIT_FOR_ATTACK_MS)).Str("holder", who).Emit();
        else if (hold)
            BotEvent("Combat", "target", "threat_hold").Bot(me).Str("what", "hold_ceiling").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Real("mine", mine).Real("share_pct", share * 100.0f).Str("against", against)
                .Real("hers", hers).Real("ceiling_pct", ceiling * 100.0f).UInt("enemies", enemies).Str("holder", who).Emit();
        else if (hers > 0.0f)
            BotEvent("Combat", "target", "threat_hold").Bot(me).Str("what", "resume_under_line").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Real("mine", mine).Real("share_pct", share * 100.0f).Str("against", against)
                .Real("hers", hers).Real("ceiling_pct", ceiling * 100.0f).Str("holder", who).Emit();
        else
            BotEvent("Combat", "target", "threat_hold").Bot(me).Str("what", "resume_window_over").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Str("against", against).Str("holder", who).Emit();
    }

    return hold;
}

void BotAI::StopAssistAttack()
{
    // Only ever stop the attack the assist itself started: the quest controller
    // (and the rotation's own self-defence) may hold a victim of its own, and
    // that one must survive this.
    if (Unit* const assistTarget = _assistTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, _assistTarget))
        if (me->GetVictim() == assistTarget)
            me->AttackStop();
}

void BotAI::StopPartyAssist(char const* why)
{
    if (_assistTarget.IsEmpty())
        return;

    // A drop ends the held pick in the event stream, so a read of the `attack` rows knows
    // which casts happened while a pick was held.
    Unit* const held = ObjectAccessor::GetUnit(*me, _assistTarget);
    BotEvent("Combat", "target", "assist").Bot(me).Str("what", "drop")
        .Str("target", held ? held->GetName() : std::string("(gone)"))
        .UInt("entry", held ? held->GetEntry() : _assistTarget.GetEntry())
        .Str("reason", why ? why : "no reason given").Emit();

    StopAssistAttack();
    _assistTarget.Clear();

    // The next enemy is a new fight: the wait-for-attack window runs again from
    // the tick it is picked, and the last ceiling decision says nothing about it.
    _assistTargetSinceMs = 0;
    _assistThreatHold = false;
    _assistHoldLogMs = 0;
}

bool BotAI::UpdatePartyAssist(Player* anchor)
{
    if (!me->IsAlive())
    {
        StopPartyAssist("the bot is dead");
        return false;
    }

    if (!sConfigMgr->GetBoolDefault("Bot.Assist.Enabled", true))
    {
        StopPartyAssist("Bot.Assist.Enabled is off");
        return false;
    }

    // What the assist needs is a *party*, not the member the
    // bot follows - the anchor is only what the follow walks behind. A bot with
    // no group, or whose whole group is elsewhere (or dead), has nothing to
    // help; a group with nobody but this bot in it is not a party either, and
    // its own defence stays the rotation's own (the negative control).
    Group* const group = me->GetGroup();
    if (!group || !HasPartyMate())
    {
        StopPartyAssist("the bot has no party mate on its map");
        return false;
    }

    // A non-tank keeps its chosen fight unless a higher-ranked marked enemy is a
    // candidate. The tank's switch rule is its threat view's
    // (`ResolveTankThreatPick`): it stays on its target until that target hits the
    // tank, so it cannot return to a mob before that mob is held.
    Unit* target = _assistTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, _assistTarget);
    if (!target)
        StopPartyAssist("it is gone from the map");
    else if (!IsAssistTargetInReach(target) || !IsPartyFighting(target) || CarriesNoDamageMark(target))
    {
        StopPartyAssist(!target->IsAlive() ? "it died"
            : HealerDamageOutOfReach(target) ? "it stands beyond the healer's damage spell range while another enemy of the fight is within it"
            : !IsAssistTargetInReach(target) ? "it left the assist's reach (leash, map or no longer attackable)"
            : !IsPartyFighting(target) ? "the party no longer fights it"
            : "it carries a no-damage mark");
        target = nullptr;
    }

    bool const isTank = sBotLfgMgr->IsPartyTank(me);

    // A non-tank lets go of a target that targets nobody while another creature of the
    // party's fight is hitting a member (`ResolvePartyAssistTarget` passes it over the same way). The
    // tank's own rule is its threat view's (an idle target is `TankHold::Idle` there).
    if (target && !isTank && !ThreatVictimOf(target) && !BotEncounter::IsPriorityAddInCombat(target)
        && PartyMemberUnderAttack(me, target))
    {
        StopPartyAssist("it targets nobody while another creature is hitting a party member");
        target = nullptr;
    }

    // A damage dealer reads its target order first: an accepted order's target replaces whatever it fights, and a hold
    // order's unit is let go.
    Unit* const ordered = _targetOrder.Accepted && BotOrder::TargetRole(_targetOrder.Role) != BotOrder::TargetRole::Hold
        ? ObjectAccessor::GetUnit(*me, _targetOrder.Target) : nullptr;
    if (target && _targetOrder.Accepted && BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Hold
        && target->GetGUID() == _targetOrder.Target)
    {
        StopPartyAssist("the controller holds damage on it");
        return false;
    }

    // In a chained pull a damage dealer takes the lowest-health creature fighting the party when it needs a target, and
    // the marks do not move it off it.
    bool const chainFocus = !isTank && sBotDungeonMgr->ChainPullFocus(me);
    if (chainFocus && !target && !ordered)
    {
        Unit* const low = ChainFocusPick([&](Unit* unit)
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && !creature->IsControlledByPlayer() && me->IsValidAttackTarget(creature)
                && !CarriesNoDamageMark(creature) && IsAssistTargetInReach(creature) && IsPartyFighting(creature)
                && sBotDungeonMgr->OpenAllowed(me, creature, "assist");
        });
        if (low)
        {
            target = low;
            _assistTarget = target->GetGUID();
            _assistTargetSinceMs = getMSTime();
            BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", "chain_pull")
                .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Str("reason", "chain_lowest_health").Emit();
        }
    }

    // A non-tank also re-picks while it holds a target, to switch to a higher-ranked marked enemy.
    if (!target || isTank || (!chainFocus && !AssistMarkList().empty()) || (ordered && ordered != target))
    {
        AssistPick const pick = ResolvePartyAssistTarget(anchor, target);
        if (!target && !pick.Target)
            return false;

        // A non-tank's marked pick whose icon ranks above the current target's (unmarked =
        // lowest). Equal ranks never switch. The tank's mark step is inside its threat view's order.
        bool const markBetter = !isTank && pick.Target && target && pick.Target != target
            && AssistMarkRank(pick.Target) < AssistMarkRank(target);
        // A damage dealer's share of the encounter's walking adds replaces whatever it fights.
        bool const spreadSwitch = !isTank && pick.Spread && target && pick.Target != target;
        // So does the target of its controller's order.
        bool const orderSwitch = pick.Ordered && target && pick.Target != target;

        if (pick.Target && (!target || (isTank && pick.Target != target) || markBetter || spreadSwitch || orderSwitch))
        {
            if (target)
                StopPartyAssist(Trinity::StringFormat("it switches to '{}' (entry {})", pick.Target->GetName(),
                    pick.Target->GetEntry()).c_str());
            target = pick.Target;
            _assistTarget = target->GetGUID();
            _assistTargetSinceMs = getMSTime();
            BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", pick.Aided->GetName())
                .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Str("reason", pick.Reason).Emit();
        }
    }

    TankPlaceSkull(target);

    return AssistEngageTarget(target, anchor);
}

void BotAI::UpdateChainGatherAssist()
{
    Group* const group = me->GetGroup();
    if (!me->IsAlive() || !group || !sConfigMgr->GetBoolDefault("Bot.Assist.Enabled", true))
    {
        StopPartyAssist("the tank gathers a chained pull");
        return;
    }

    CombatPosture const posture = ResolveCombatPosture(me);
    float const reach = PostureReach(me, posture);
    auto const usable = [&](Unit* unit) -> bool
    {
        Creature* const creature = unit ? unit->ToCreature() : nullptr;
        if (!creature || !creature->IsAlive() || creature->IsControlledByPlayer() || !me->IsValidAttackTarget(creature)
            || CarriesNoDamageMark(creature))
            return false;
        if (posture == CombatPosture::Melee ? !me->IsWithinMeleeRange(creature) : me->GetDistance(creature) > reach)
            return false;
        if (!me->IsWithinLOSInMap(creature))
            return false;
        return sBotDungeonMgr->OpenAllowed(me, creature, "chain_assist");
    };

    Unit* target = _assistTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, _assistTarget);
    if (target && !usable(target))
    {
        StopPartyAssist("it is out of the reach of the chained pull's wait point");
        target = nullptr;
    }

    if (!target)
    {
        // The candidates are what attacks a member: during the gather that is the tank's growing pack.
        Unit* const best = ChainFocusPick(usable);
        if (!best)
        {
            StopAssistAttack();
            return;
        }
        target = best;
        _assistTarget = target->GetGUID();
        _assistTargetSinceMs = getMSTime();
        BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", "chain_gather")
            .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Str("reason", "chain_gather").Emit();
    }

    if (me->GetVictim() != target)
    {
        if (me->IsMounted() || me->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(me);
        me->Attack(target, posture == CombatPosture::Melee && !StealthHoldsMelee(me, target));
        if (!me->IsInCombatWith(target))
            me->SetInCombatWith(target);
    }
    FaceForAction(me, target);
}

Unit* BotAI::ChainFocusPick(std::function<bool(Unit*)> const& usable) const
{
    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;
    Unit* best = nullptr;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member->GetMap() != me->GetMap())
            continue;
        for (Unit* const attacker : member->getAttackers())
            if (attacker && (!best || attacker->GetHealth() < best->GetHealth()) && usable(attacker))
                best = attacker;
    }
    return best;
}

void BotAI::RefreshCarriedTarget(Player* anchor)
{
    if (!me->IsAlive() || !sConfigMgr->GetBoolDefault("Bot.Assist.Enabled", true) || !me->GetGroup() || !HasPartyMate())
        return;

    Unit* target = _assistTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, _assistTarget);
    bool const stale = !target || !target->IsAlive() || !IsAssistTargetInReach(target) || !IsPartyFighting(target)
        || CarriesNoDamageMark(target);
    Unit* const ordered = _targetOrder.Accepted && BotOrder::TargetRole(_targetOrder.Role) != BotOrder::TargetRole::Hold
        ? ObjectAccessor::GetUnit(*me, _targetOrder.Target) : nullptr;
    if (!stale && (!ordered || ordered == target))
        return;

    AssistPick const pick = ResolvePartyAssistTarget(anchor, stale ? nullptr : target);
    if (!pick.Target || pick.Target == target || !sBotDungeonMgr->OpenAllowed(me, pick.Target, "assist"))
        return;
    if (target)
        StopPartyAssist(stale ? (!target->IsAlive() ? "it died" : "it left the fight while the bot holds a carried area")
            : Trinity::StringFormat("it switches to '{}' (entry {})", pick.Target->GetName(), pick.Target->GetEntry()).c_str());
    else
        StopPartyAssist("it is gone from the map");
    _assistTarget = pick.Target->GetGUID();
    _assistTargetSinceMs = getMSTime();
    BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", pick.Aided ? pick.Aided->GetName() : std::string())
        .Str("target", pick.Target->GetName()).UInt("entry", pick.Target->GetEntry()).Str("reason", pick.Reason)
        .Bool("carried_spot", true).Emit();
    if (me->GetVictim() != pick.Target)
    {
        me->Attack(pick.Target, !StealthHoldsMelee(me, pick.Target));
        if (!me->IsInCombatWith(pick.Target))
            me->SetInCombatWith(pick.Target);
    }
    FaceForAction(me, pick.Target);
}

bool BotAI::AssistEngageTarget(Unit* target, Player* anchor)
{
    // The ceiling sits on top of the three-target rule -
    // the enemy stays picked (the assist must not re-decide it every tick), the
    // bot just does not swing at it while it is over the line. `false` here means
    // "the assist is not chasing anything right now": the caller re-issues the
    // follow, which is both the posture that cannot pull and the one that keeps
    // the follower with the party instead of parked in the mob's face.
    // Only the tank opens. A non-tank in a dungeon run with its tank alive does not attack a creature that
    // is not already fighting the party (the tank's pull target walked to, a Skull mark on an idle mob): it waits,
    // following, for the tank's opener.
    if (!sBotDungeonMgr->OpenAllowed(me, target, "assist"))
    {
        StopAssistAttack();
        return false;
    }

    if (AssistHoldsForThreat(target, anchor))
    {
        StopAssistAttack();
        return false;
    }

    if (me->GetVictim() != target)
    {
        // A mounted player cannot start an attack at all: `Unit::Attack` refuses
        // while `IsMounted()` ("player cannot attack in mount state") and the
        // travel layer keeps a bot mounted out of combat - the same gate the cast
        // and quest-attack paths put before their own call. The
        // mount executor only mounts out of combat, so the bot re-mounts for
        // travelling on its own.
        if (me->IsMounted() || me->HasAuraType(SPELL_AURA_MOUNTED))
        {
            BotTravelMgr::Dismount(me);
            BotEvent("Combat", "target", "assist").Bot(me).Str("what", "dismounted").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Emit();
        }

        me->Attack(target, !StealthHoldsMelee(me, target));

        // A player's `Attack` alone does not put it in combat with its victim -
        // only the victim's own retaliation or the first damage does - and the
        // rotation's steps are gated on combat. A follower that merely
        // auto-attacks would close in silently, cast nothing on the way, and (if
        // the chase ever stops outside melee) never fight at all; live, the four
        // assisting bots held `victim Deviate Ravager` with `inCombat 0`, dealt
        // no damage and cast nothing. Joining the party's fight is exactly what
        // the assist means, so the bot enters combat with the enemy it was told
        // to help kill.
        if (!me->IsInCombatWith(target))
            me->SetInCombatWith(target);
    }

    // Auto-attack only swings inside a 120-degree frontal arc, and MoveChase
    // only turns the bot while it is moving, so keep facing the target.
    FaceForAction(me, target);

    // Where it stands is the role's business. Until this, every
    // assisting member - the tank, a mage, the healer - was closed to the same
    // melee range of the victim, so the tank had no posture of its own to keep and
    // a ranged member stood in the front arc.
    UpdateCombatPosture(target, anchor);

    return true;
}

bool BotAI::UpdatePartyAssistOpenWorld()
{
    if (!me->IsAlive())
    {
        StopPartyAssist("the bot is dead");
        return false;
    }

    Group* const group = me->GetGroup();
    if (!group || !HasPartyMate())
    {
        StopPartyAssist("the bot has no party mate on its map");
        return false;
    }

    // The one target: the victim of the real player this bot follows (per-bot
    // anchor). An all-bot outdoor group is inert: `IsRealPlayer` refuses every
    // bot session, so a bot never assists another bot out here.
    Player* const anchor = ResolveFollowTarget();
    if (!anchor || !IsRealPlayer(anchor))
    {
        StopPartyAssist("it follows no real player");
        return false;
    }

    Unit* const wanted = anchor->GetVictim();
    if (!IsAssistTargetInReach(wanted))
    {
        StopPartyAssist("the followed player has no victim in reach");
        return false;
    }

    if (_assistTarget != wanted->GetGUID())
    {
        StopPartyAssist("the followed player changed victim");
        _assistTarget = wanted->GetGUID();
        _assistTargetSinceMs = getMSTime();
        BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", anchor->GetName())
            .Str("target", wanted->GetName()).UInt("entry", wanted->GetEntry()).Str("reason", "the followed player's victim").Emit();
    }

    return AssistEngageTarget(wanted, anchor);
}

void BotAI::UpdateQuestingAssist(bool enabled)
{
    static constexpr uint32 BOT_QUEST_ASSIST_CAP_MS = 60000;
    uint32 const now = getMSTime();

    if (_questAssistStartMs)
    {
        bool release = !enabled || !me->IsAlive() || sBotQuestMgr->RouteInTransit(me);
        char const* reason = release ? "disabled, dead or the route is in transit" : "";
        bool capped = false;
        if (!release && now - _questAssistStartMs >= BOT_QUEST_ASSIST_CAP_MS)
        {
            release = true;
            capped = true;
            reason = "60 s cap";
        }
        if (!release)
        {
            Player* const anchor = ResolveFollowTarget();
            // `false` also means "holding the swing" (wait-for-attack / threat ceiling): the enemy is
            // still picked then, and the hold stays; only a dropped pick ends it.
            release = !anchor || (!UpdatePartyAssistOpenWorld() && _assistTarget.IsEmpty());
            if (release)
                reason = "the followed player's fight ended (no victim, victim dead or out of reach)";
        }

        if (!release)
            return;

        if (capped)
        {
            _questAssistCapped = _questAssistVictim;
            BotEvent("Combat", "target", "assist").Bot(me).Str("what", "quest_cap_expired").UInt("cap_s", BOT_QUEST_ASSIST_CAP_MS / 1000).Emit();
        }
        BotEvent("Combat", "target", "assist").Bot(me).Str("what", "quest_ends").UInt("ms", now - _questAssistStartMs).Str("reason", reason).Emit();
        StopPartyAssist("the questing assist ended");
        sBotQuestMgr->ReleaseRoute(me, now);
        _questAssistStartMs = 0;
        _questAssistVictim.Clear();
        return;
    }

    if (!enabled || !me->IsAlive())
        return;

    Group* const group = me->GetGroup();
    if (!group || !HasPartyMate())
        return;

    Player* const anchor = ResolveFollowTarget();
    if (!anchor || !IsRealPlayer(anchor) || anchor->GetMap() != me->GetMap())
        return;

    Unit* const wanted = anchor->GetVictim();
    if (!wanted)
    {
        // The fight is over: the next victim is a new fight, so the cap memory ends with it.
        _questAssistCapped.Clear();
        return;
    }
    if (!IsAssistTargetInReach(wanted) || wanted->GetGUID() == _questAssistCapped)
        return;

    // The carve-out: the route's own target (or a retreat / hold-off), a trip in transit, a
    // cast in flight, or any fight of its own other than the one being helped is never overridden.
    if (sBotQuestMgr->HoldsRouteTarget(me) || sBotQuestMgr->RouteInTransit(me)
        || me->HasUnitState(UNIT_STATE_CASTING) || (me->GetVictim() && me->GetVictim() != wanted))
        return;

    sBotQuestMgr->HoldRoute(me, now);
    if (!sBotQuestMgr->IsRouteHeld(me))
        return;     // no route state yet: nothing to yield

    _questAssistStartMs = now ? now : 1;
    _questAssistVictim = wanted->GetGUID();
    if (!UpdatePartyAssistOpenWorld() && _assistTarget.IsEmpty())
    {
        StopPartyAssist("the questing assist could not engage");
        sBotQuestMgr->ReleaseRoute(me, now);
        _questAssistStartMs = 0;
        _questAssistVictim.Clear();
    }
}

BotAI::CombatPosture BotAI::ResolveCombatPosture(Player* bot)
{
    // The tank, by the framework's own definition of one - the finder's role for
    // this run, else the specialization's (`BotLfgMgr::IsPartyTank`, which
    // `ResolveThreatReference` and the healer's target picker already read). It is
    // the role that *has* to be in melee range for its own abilities to do
    // anything.
    if (sBotLfgMgr->IsPartyTank(bot))
        return CombatPosture::Melee;

    // The party's healer: it heals from range and has nothing to do in the front
    // arc of the thing being tanked (`BotRotationMgr::IsPartyHealer` - the same
    // role-first, specialization-second lookup). a healer whose strategy
    // row says `posture melee` (Holy Paladin, Mistweaver) fights in melee instead;
    // its heal targeting stays the healer's.
    if (sBotRotationMgr->IsPartyHealer(bot))
        return IsMeleeHealer(bot) ? CombatPosture::Melee : CombatPosture::Healer;

    // The strategy row's own posture directive (`posture melee|ranged`) outranks the class/spec tables.
    if (Optional<bool> const rowPosture = sBotRotationMgr->StrategyRangedPosture(bot))
        return *rowPosture ? CombatPosture::Ranged : CombatPosture::Melee;

    ChrSpecializationEntry const* const spec = sChrSpecializationStore.LookupEntry(uint32(bot->GetPrimarySpecialization()));

    // A bot with no real specialization - the `Initial` pseudo-spec at
    // `INITIAL_SPECIALIZATION_INDEX` is what every class holds below level 10 -
    // is classified by its class: every specialization of a
    // Mage, Warlock, Priest and Evoker casts, and two of a Hunter's three shoot,
    // so they open from range; every other class has at least one melee
    // specialization and keeps closing in.
    if (!spec || spec->OrderIndex >= INITIAL_SPECIALIZATION_INDEX)
        return InitialClassFightsAtRange(bot->GetClass()) ? CombatPosture::Ranged : CombatPosture::Melee;

    // A damage dealer whose specialization fights in melee closes in like the tank.
    return SpecFightsInMelee(spec->ClassID, spec->OrderIndex) ? CombatPosture::Melee : CombatPosture::Ranged;
}

bool BotAI::IsMeleeHealer(Player* bot)
{
    if (!sBotRotationMgr->IsPartyHealer(bot))
        return false;
    Optional<bool> const rowPosture = sBotRotationMgr->StrategyRangedPosture(bot);
    // In a boss encounter the party healer takes the healer band (its heal reach, line of sight) whatever
    // its strategy row's posture: a melee healer stands in every area the boss lands on the tank. A row with
    // `boss_melee_from <spell>` keeps a healer that knows the spell in melee there too (a build whose rotation spends
    // its resources on melee-range damage abilities).
    return rowPosture && !*rowPosture
        && (!InBossEncounter(bot, bot->GetVictim()) || sBotRotationMgr->KeepsMeleeInBossEncounter(bot));
}

bool BotAI::HoldsHealerPosture(Player* bot)
{
    return ResolveCombatPosture(bot) == CombatPosture::Healer || IsMeleeHealer(bot);
}

float BotAI::ResolveEngageStandOff(Player* bot, uint32* spellId, float* spellRange)
{
    CombatPosture const posture = ResolveCombatPosture(bot);
    if (posture == CombatPosture::Melee)
    {
        if (spellId)
            *spellId = 0;
        if (spellRange)
            *spellRange = 0.0f;
        return 0.0f;
    }

    // Cached on what the answer depends on: the level (spells learned) and the
    // specialization (the rotation). The posture is in the key too, so a role
    // change (a finder run's healer) is a fresh answer.
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    uint64 const key = (uint64(bot->GetLevel()) << 40) | (uint64(uint32(bot->GetPrimarySpecialization())) << 8) | uint64(uint8(posture)) | (uint64(1) << 63);
    if (!ai || ai->_engageStandOffKey != key)
    {
        uint32 bestSpell = 0;
        float const bestRange = sBotRotationMgr->LongestRotationSpellRange(bot, BOT_ENGAGE_MIN_SPELL_RANGE, BOT_ENGAGE_MAX_SPELL_RANGE, bestSpell);

        float standOff = bestSpell
            ? std::max(bestRange - BOT_ENGAGE_RANGE_MARGIN, BOT_ENGAGE_MIN_SPELL_RANGE)
            : sConfigMgr->GetFloatDefault("Bot.Combat.RangedDistance", BOT_COMBAT_RANGED_DISTANCE);

        if (!ai)
        {
            // The healer still stands no further out than it heals from.
            if (posture == CombatPosture::Healer)
                standOff = std::min(standOff, sBotRotationMgr->HealRange(bot));
            if (spellId)
                *spellId = bestSpell;
            if (spellRange)
                *spellRange = bestSpell ? bestRange : 0.0f;
            return standOff;
        }

        ai->_engageStandOffKey = key;
        ai->_engageStandOff = standOff;
        ai->_engageStandOffSpell = bestSpell;
        ai->_engageStandOffSpellRange = bestSpell ? bestRange : 0.0f;
    }

    if (spellId)
        *spellId = ai->_engageStandOffSpell;
    if (spellRange)
        *spellRange = ai->_engageStandOffSpellRange;
    // The healer still stands no further out than it heals from (its heal reach follows its talents, so it is not
    // part of the cached answer).
    return posture == CombatPosture::Healer ? std::min(ai->_engageStandOff, sBotRotationMgr->HealRange(bot)) : ai->_engageStandOff;
}

float BotAI::PostureReach(Player* bot, CombatPosture posture)
{
    if (posture == CombatPosture::Melee)
        return 0.0f;
    if (posture == CombatPosture::Healer)
        return sBotRotationMgr->HealRange(bot);
    float range = 0.0f;
    ResolveEngageStandOff(bot, nullptr, &range);
    return range > 0.0f ? range : sConfigMgr->GetFloatDefault("Bot.Combat.RangedDistance", BOT_COMBAT_RANGED_DISTANCE);
}

void BotAI::NoteBotEngage(Player* bot, Unit* target)
{
    if (!bot || !target)
        return;
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
    {
        ai->_evBotEngageMs = getMSTime();
        ai->_evBotEngageGuid = target->GetGUID();
    }
}

namespace
{
    // How long a creature the bot is in combat with stays un-engaged, out of the bot's sight and off its
    // navmesh path (without the bot getting nearer) before the bot drops it; how often that is read, and how long the
    // bot then leaves the creature alone.
    constexpr uint32 BOT_UNREACHABLE_UNENGAGED_MS = 4000;
    constexpr uint32 BOT_UNREACHABLE_CHECK_MS = 1000;
    constexpr uint32 BOT_UNREACHABLE_FORGET_MS = 120000;
    constexpr float BOT_UNREACHABLE_PROGRESS_YD = 1.0f;
    // A path that ends farther than this from the creature does not reach it.
    constexpr float BOT_UNREACHABLE_PATH_END_YD = 5.0f;
    // A dropped creature that moved this far from where it was dropped is judged afresh.
    constexpr float BOT_UNREACHABLE_MOVED_YD = 5.0f;
}


void BotAI::DropSightBlockedVictim(uint32 now)
{
    for (auto itr = _sightBlocked.begin(); itr != _sightBlocked.end();)
        itr = getMSTimeDiff(itr->second, now) >= BOT_SIGHT_BLOCKED_FORGET_MS ? _sightBlocked.erase(itr) : std::next(itr);

    // A boss is never left: the stand and the chase bring it back into sight.
    Unit* const victim = me->GetVictim();
    Creature const* const victimCreature = victim ? victim->ToCreature() : nullptr;
    if (!victim || !victim->IsAlive() || !me->IsAlive() || !me->GetGroup() || !me->GetMap()->IsDungeon()
        || (victimCreature && (victimCreature->isWorldBoss() || victimCreature->IsDungeonBoss())) || me->IsWithinLOSInMap(victim))
    {
        _sightWatch = SightWatch();
        return;
    }
    if (_sightWatch.Victim != victim->GetGUID()
        || me->GetExactDist(_sightWatch.X, _sightWatch.Y, _sightWatch.Z) > BOT_SIGHT_BLOCKED_MOVE_YD)
    {
        _sightWatch.Victim = victim->GetGUID();
        _sightWatch.SinceMs = now ? now : 1;
        _sightWatch.X = me->GetPositionX();
        _sightWatch.Y = me->GetPositionY();
        _sightWatch.Z = me->GetPositionZ();
        return;
    }
    uint32 const stallMs = getMSTimeDiff(_sightWatch.SinceMs, now);
    if (stallMs < BOT_SIGHT_BLOCKED_MS)
        return;

    // Only for another enemy of the fight that the bot sees: a lone enemy out of sight is the stand's and the chase's.
    Unit* other = nullptr;
    for (Unit* const enemy : PartyFightEnemies(me))
        if (enemy != victim && enemy->IsAlive() && me->IsWithinLOSInMap(enemy) && IsAssistTargetInReach(enemy))
        {
            other = enemy;
            break;
        }
    if (!other)
        return;

    _sightBlocked[victim->GetGUID()] = now ? now : 1;
    _sightWatch = SightWatch();
    BotEvent("Combat", "target", "sight_blocked").Bot(me).Str("unit", victim->GetName()).UInt("entry", victim->GetEntry())
        .Real("distance", me->GetExactDist(victim)).Real("dz", me->GetPositionZ() - victim->GetPositionZ())
        .UInt("stall_ms", stallMs).Str("next", other->GetName()).UInt("next_entry", other->GetEntry()).Emit();
    if (_assistTarget == victim->GetGUID())
        StopPartyAssist("the bot stands out of its sight and sees another enemy of the fight");
    me->AttackStop();
    if (MotionMaster* const motion = me->GetMotionMaster();
        motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        motion->Remove(CHASE_MOTION_TYPE);
}

bool BotAI::HoldsUnreachable(Player* bot, ObjectGuid const& guid)
{
    if (!bot)
        return false;
    BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
    if (!ai)
        return false;
    auto const itr = ai->_unreachableDropped.find(guid);
    if (itr == ai->_unreachableDropped.end() || getMSTimeDiff(itr->second.Ms, getMSTime()) >= BOT_UNREACHABLE_FORGET_MS)
        return false;
    // A creature that engaged (it fights someone: its chase and the core's evade hold it) or walked off its spot (a
    // patrol, which may walk to the party) is no longer the one the bot dropped.
    if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid))
        if (creature->IsEngaged() || creature->GetExactDist(itr->second.X, itr->second.Y, itr->second.Z) > BOT_UNREACHABLE_MOVED_YD)
            return false;
    return true;
}

void BotAI::DropUnreachableUnengaged(uint32 now)
{
    if (_unreachableCheckMs && getMSTimeDiff(_unreachableCheckMs, now) < BOT_UNREACHABLE_CHECK_MS)
        return;
    _unreachableCheckMs = now ? now : 1;

    for (auto itr = _unreachableDropped.begin(); itr != _unreachableDropped.end();)
        itr = getMSTimeDiff(itr->second.Ms, now) >= BOT_UNREACHABLE_FORGET_MS ? _unreachableDropped.erase(itr) : std::next(itr);

    if (!me->IsAlive() || !me->IsInWorld() || me->GetCombatManager().GetPvECombatRefs().empty())
    {
        _unreachableWatch.clear();
        return;
    }

    struct Drop
    {
        ObjectGuid Guid;
        uint32 PathType = 0;
        uint64 DoorSpawn = 0;
        float Dist = 0.0f;
        uint32 StallMs = 0;
    };
    std::vector<Drop> drops;
    std::unordered_set<ObjectGuid> watched;

    for (auto const& [guid, ref] : me->GetCombatManager().GetPvECombatRefs())
    {
        Creature* const creature = ref->GetOther(me)->ToCreature();
        if (!creature || !creature->IsAlive() || !creature->IsInWorld())
            continue;
        // An engaged creature runs its own chase, and the core's no-path evade ends a fight it cannot reach.
        if (creature->IsEngaged() || creature->GetThreatManager().IsThreatenedBy(me, true))
            continue;
        // In sight, the bot's spells reach it, and the first that lands engages it.
        if (me->IsWithinLOSInMap(creature))
            continue;

        PathGenerator path(me);
        bool const built = path.CalculatePath(creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), false);
        G3D::Vector3 const& end = path.GetActualEndPosition();
        bool const reaches = built && !(path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)) && !path.GetDoorCut().Cut
            && creature->GetExactDist(end.x, end.y, end.z) <= BOT_UNREACHABLE_PATH_END_YD;
        if (reaches)
            continue;

        watched.insert(guid);
        float const dist = me->GetExactDist(creature);
        auto [watch, fresh] = _unreachableWatch.try_emplace(guid);
        if (fresh || dist < watch->second.BestDist - BOT_UNREACHABLE_PROGRESS_YD)
        {
            watch->second.SinceMs = now ? now : 1;
            watch->second.BestDist = dist;
            continue;
        }

        uint32 const stallMs = getMSTimeDiff(watch->second.SinceMs, now);
        if (stallMs < BOT_UNREACHABLE_UNENGAGED_MS)
            continue;

        Drop drop;
        drop.Guid = guid;
        drop.PathType = built ? uint32(path.GetPathType()) : 0u;
        drop.DoorSpawn = path.GetDoorCut().Cut ? path.GetDoorCut().DoorSpawnId : 0;
        drop.Dist = dist;
        drop.StallMs = stallMs;
        drops.push_back(drop);
    }

    for (auto itr = _unreachableWatch.begin(); itr != _unreachableWatch.end();)
        itr = watched.count(itr->first) ? std::next(itr) : _unreachableWatch.erase(itr);

    for (Drop const& drop : drops)
    {
        _unreachableWatch.erase(drop.Guid);

        Creature* const creature = ObjectAccessor::GetCreature(*me, drop.Guid);
        if (!creature)
            continue;

        UnreachableDrop& dropped = _unreachableDropped[drop.Guid];
        dropped.Ms = now ? now : 1;
        dropped.X = creature->GetPositionX();
        dropped.Y = creature->GetPositionY();
        dropped.Z = creature->GetPositionZ();

        bool const wasVictim = me->GetVictim() == creature;
        if (_assistTarget == drop.Guid)
            StopPartyAssist("it never engaged and the bot can neither see nor walk to it");
        if (me->GetVictim() == creature)
            me->AttackStop();
        if (MotionMaster* const motion = me->GetMotionMaster();
            motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            if (AbstractFollower const* const chase = dynamic_cast<AbstractFollower const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
                chase && chase->GetTarget() == creature)
                motion->Remove(CHASE_MOTION_TYPE);

        auto const& refs = me->GetCombatManager().GetPvECombatRefs();
        bool ended = false;
        if (auto const ref = refs.find(drop.Guid); ref != refs.end())
        {
            ref->second->EndCombat();
            ended = true;
        }

        BotEvent("Combat", "target", "unreachable").Bot(me).Str("side", "bot").Str("unit", drop.Guid.ToString())
            .UInt("entry", creature->GetEntry()).Str("name", creature->GetName()).UInt("spawn_id", creature->GetSpawnId())
            .UInt("path_type", drop.PathType).UInt("door_spawn", drop.DoorSpawn).Real("dist", drop.Dist).UInt("stall_ms", drop.StallMs)
            .Bool("creature_in_combat", creature->IsInCombat()).Bool("was_victim", wasVictim).Bool("combat_ended", ended)
            .Bool("bot_in_combat", me->IsInCombat()).UInt("combat_refs_left", uint32(refs.size()))
            .Real("unit_x", creature->GetPositionX()).Real("unit_y", creature->GetPositionY()).Real("unit_z", creature->GetPositionZ())
            .Str("reset", "dropped").Emit();
    }
}

bool BotAI::PartyAssistHoldsTarget(Player* bot)
{
    if (!bot)
        return false;
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    if (!ai || ai->_assistTarget.IsEmpty())
        return false;
    Unit* const target = ObjectAccessor::GetUnit(*bot, ai->_assistTarget);
    return target && target->IsAlive();
}

uint8 MoveOwnerRank(MoveOwner owner)
{
    switch (owner)
    {
        case MoveOwner::Liquid:    return 13;
        case MoveOwner::Breath:    return 12;
        case MoveOwner::Soak:      return 11;
        case MoveOwner::Intercept: return 10;
        case MoveOwner::Arena:     return 9;
        case MoveOwner::WalkOut:   return 8;
        case MoveOwner::Hazard:    return 7;
        case MoveOwner::TankSwap:  return 6;
        case MoveOwner::Kick:      return 5;
        case MoveOwner::Stand:     return 4;
        case MoveOwner::Assist:    return 3;
        case MoveOwner::FaceHold:  return 3;
        case MoveOwner::Run:       return 2;
        case MoveOwner::Follow:    return 1;
        default:                   return 0;
    }
}

char const* MoveOwnerName(MoveOwner owner)
{
    switch (owner)
    {
        case MoveOwner::Liquid:    return "liquid";
        case MoveOwner::Breath:    return "breath";
        case MoveOwner::Soak:      return "soak";
        case MoveOwner::Intercept: return "intercept";
        case MoveOwner::Arena:     return "arena";
        case MoveOwner::WalkOut:   return "walk_out";
        case MoveOwner::Hazard:    return "hazard";
        case MoveOwner::TankSwap:  return "tank_swap";
        case MoveOwner::Kick:      return "kick";
        case MoveOwner::Stand:     return "stand";
        case MoveOwner::Assist:    return "assist";
        case MoveOwner::FaceHold:  return "face_hold";
        case MoveOwner::Run:       return "run";
        case MoveOwner::Follow:    return "follow";
        default:                   return "none";
    }
}

bool MoveOwnerRefuses(MoveOwner owner, MoveOwner asker, bool carriedHold)
{
    if (MoveOwnerRank(asker) >= MoveOwnerRank(owner))
        return false;
    // The kick, the engage chase (the rotation's start_attack, its no-victim engage) and the facing hold's restored
    // chase run outside UpdateInstanceParty's chain and still replace a soak, intercept, arena, hazard or tank swap
    // move; only the walk-out and the liquid and breath step-outs refuse them.
    if (asker == MoveOwner::Kick || asker == MoveOwner::Assist || asker == MoveOwner::FaceHold)
        switch (owner)
        {
            case MoveOwner::Soak:
            case MoveOwner::Intercept:
            case MoveOwner::Arena:
            case MoveOwner::TankSwap:
                return false;
            case MoveOwner::Hazard:
                if (!carriedHold)
                    return false;
                break;
            default:
                break;
        }
    // The run's own moves stand down through BotDungeonMgr's movementOverridden (hazard, walk-out); a move the run
    // issues outside it (the tank's hold-spot stop) still replaces the mechanic's move, as only the liquid and breath
    // step-outs, which end the tick before the run, refuse it.
    if (asker == MoveOwner::Run)
        return owner == MoveOwner::Liquid || owner == MoveOwner::Breath;
    return true;
}

namespace
{
    /// A refusal of one owner and caller is written at most this often; the row counts the refusals it stands for.
    constexpr uint32 MOVE_REFUSAL_EMIT_MS = 2000;
}

void BotAI::FlushMoveRefusals()
{
    for (auto& [key, refusal] : _moveRefusals)
        if (refusal.Pending)
        {
            std::size_t const bar = key.find('|');
            BotEvent("Movement", "owner", "refused").Bot(me).Str("owner", key.substr(0, bar)).Str("asker", MoveOwnerName(refusal.Asker))
                .Str("caller", key.substr(bar + 1)).UInt("count", refusal.Pending).Bool("flush", true).Emit();
            refusal.Pending = 0;
        }
    _moveRefusals.clear();
}

bool BotAI::ClaimMove(MoveOwner owner, char const* caller, uint32 untilMs)
{
    uint32 const now = getMSTime();
    bool const live = _moveOwner != MoveOwner::None && int32(_moveOwnerUntilMs - now) > 0;
    if (live && _moveOwner == owner)
    {
        _moveOwnerUntilMs = untilMs;
        return true;
    }
    if (live && MoveOwnerRank(_moveOwner) > MoveOwnerRank(owner))
        return false;
    if (_moveOwner != MoveOwner::None)
        ReleaseMove(_moveOwner, live ? "taken_over" : "expired");
    _moveOwner = owner;
    _moveOwnerSinceMs = now ? now : 1;
    _moveOwnerUntilMs = untilMs;
    _moveOwnerCaller = caller;
    _moveOwnerRefusals = 0;
    BotEvent("Movement", "owner", "claim").Bot(me).Str("owner", MoveOwnerName(owner)).Str("caller", caller)
        .UInt("until_ms", getMSTimeDiff(now, untilMs)).Bool("in_combat", me->IsInCombat()).Emit();
    return true;
}

void BotAI::ReleaseMove(MoveOwner owner, char const* why)
{
    if (owner == MoveOwner::None || _moveOwner != owner)
        return;
    FlushMoveRefusals();
    BotEvent("Movement", "owner", "release").Bot(me).Str("owner", MoveOwnerName(owner)).Str("caller", _moveOwnerCaller)
        .Str("why", why).UInt("held_ms", getMSTimeDiff(_moveOwnerSinceMs, getMSTime())).UInt("refused", _moveOwnerRefusals).Emit();
    _moveOwner = MoveOwner::None;
    _moveOwnerSinceMs = 0;
    _moveOwnerUntilMs = 0;
    _moveOwnerCaller.clear();
    _moveOwnerRefusals = 0;
}

bool BotAI::MayMove(MoveOwner asker, char const* caller)
{
    if (_moveOwner == MoveOwner::None)
        return true;
    uint32 const now = getMSTime();
    if (int32(_moveOwnerUntilMs - now) <= 0)
    {
        ReleaseMove(_moveOwner, "expired");
        return true;
    }
    if (!MoveOwnerRefuses(_moveOwner, asker, _moveOwner == MoveOwner::Hazard && CarriedKeepsFeet()))
        return true;
    ++_moveOwnerRefusals;
    MoveRefusal& refusal = _moveRefusals[std::string(MoveOwnerName(_moveOwner)) + '|' + caller];
    refusal.Asker = asker;
    ++refusal.Pending;
    if (!refusal.LastEmitMs || getMSTimeDiff(refusal.LastEmitMs, now) >= MOVE_REFUSAL_EMIT_MS)
    {
        refusal.LastEmitMs = now ? now : 1;
        MovementGeneratorType const active = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        BotEvent("Movement", "owner", "refused").Bot(me).Str("owner", MoveOwnerName(_moveOwner)).Str("asker", MoveOwnerName(asker))
            .Str("caller", caller).UInt("count", refusal.Pending).Bool("flush", false).Str("owner_caller", _moveOwnerCaller)
            .UInt("held_ms", getMSTimeDiff(_moveOwnerSinceMs, now)).UInt("active_type", uint32(active)).Emit();
        refusal.Pending = 0;
    }
    return false;
}

bool BotAI::CarriedKeepsFeet() const
{
    if (!_carriedActive || !_carriedHasSpot)
        return false;
    BotEncounter::NoGo noGo;
    return BotEncounter::ActiveNoGo(me, noGo) && noGo.Rule->Carried.Aura == _carriedSpellId && noGo.Rule->Carried.DispelMinYd > 0.0f
        && me->HasAura(_carriedSpellId);
}

bool BotAI::MayMoveBot(Player* bot, MoveOwner asker, char const* caller)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    return !ai || ai->MayMove(asker, caller);
}

void BotAI::ChaseForEngage(Player* bot, Unit* target, float standOff, MoveOwner asker, char const* caller)
{
    // A chase toward a target is the bot's own engage (`Combat.rotation.engage` started_by).
    NoteBotEngage(bot, target);
    // A higher movement owner holds the bot's feet: the engage keeps its attack and skips the chase.
    if (!MayMoveBot(bot, asker, caller))
        return;
    // A facing cast on this target holds the bot's movement (its strafe or its stop) until
    // the cast ends; the quest controller's per-tick re-issue must not put the back-off chase back.
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()); ai && ai->_faceHold.Active && ai->_faceHold.Target == target->GetGUID())
    {
        if (ai->_faceHold.Strafe || ai->_faceHold.StandStill)
            return;
        // A chase installed mid-cast (the bot was attacked while travelling and engages now) re-paths
        // away while the target stands inside its band's floor (`ChaseMovementGenerator::Update`:
        // the range's minimum plus both hitboxes, or CONTACT_DISTANCE for the bare chase). That is the away move the hold replaces with a strafe;
        // the engage chase is what the cast's end re-installs.
        // Measured as the core measures it (`PositionOkay`'s `IsInDist`: the 3D centre distance), so a
        // target on a ledge or a ramp over the bot is held exactly when the chase would back off.
        float const floor = standOff > 0.0f ? bot->GetCombatReach() + target->GetCombatReach() : CONTACT_DISTANCE;
        ai->NoteChaseFloorSplit(target, floor, 0.0f, "engage_chase");
        if (bot->GetExactDist(target) < floor)
        {
            ai->_faceHold.RestoreTarget = target->GetGUID();
            ai->_faceHold.RestoreHasAngle = false;
            ai->_faceHold.RestoreHasRange = standOff > 0.0f;
            if (standOff > 0.0f)
            {
                ChaseRange const range(0.0f, standOff);
                ai->_faceHold.RestoreMin = range.MinRange;
                ai->_faceHold.RestoreMinTol = range.MinTolerance;
                ai->_faceHold.RestoreMaxTol = range.MaxTolerance;
                ai->_faceHold.RestoreMax = range.MaxRange;
            }
            ai->BeginFaceHoldStrafe(target, "engage_chase");
            return;
        }
    }
    // Melee keeps the bare chase exactly: its default range is the game's own
    // melee range. A ranged posture approaches until it is inside its stand-off
    // and no further: the minimum of 0 means a mob that walks onto the caster
    // does not walk it back out (the user's decision: stand and cast, no kite).
    if (BotSteer::SteerBeyondHorizon(bot, target, "chase"))
        return;
    if (standOff <= 0.0f)
        bot->GetMotionMaster()->MoveChase(target);
    else
        bot->GetMotionMaster()->MoveChase(target, ChaseRange(0.0f, standOff));
}

bool BotAI::HoldsEngageForStealth(Player* bot, Unit* target)
{
    static constexpr uint32 SPELL_ROGUE_STEALTH = 1784;
    static constexpr uint32 HOLD_MS = 2500;
    static std::mutex lock;
    static std::unordered_map<ObjectGuid, std::pair<ObjectGuid, uint32>> holds;
    std::lock_guard<std::mutex> guard(lock);

    if (!bot || !target || bot->GetClass() != CLASS_ROGUE)
        return false;

    // A rogue engages without the hold when it is in combat already, Stealth is not known, or its
    // cooldown is longer than the window (the fight's `Combat.rotation.engage` row is the record).
    auto const decline = [&]()
    {
        holds.erase(bot->GetGUID());
        return false;
    };

    SpellInfo const* stealth = sSpellMgr->GetSpellInfo(SPELL_ROGUE_STEALTH, DIFFICULTY_NONE);
    int64 const cooldownMs = stealth ? int64(std::chrono::duration_cast<Milliseconds>(bot->GetSpellHistory()->GetRemainingCooldown(stealth)).count()) : -1;
    if (bot->HasAuraType(SPELL_AURA_MOD_STEALTH))
    {
        holds.erase(bot->GetGUID());
        return false;
    }
    if (bot->IsInCombat())
        return decline();
    if (!stealth || !bot->HasSpell(SPELL_ROGUE_STEALTH))
        return decline();

    uint32 const now = getMSTime();
    auto it = holds.find(bot->GetGUID());
    if (it == holds.end() || it->second.first != target->GetGUID())
    {
        // A fresh hold only when Stealth can be cast inside the window: its 2 s cooldown starts when
        // the aura goes (a mount removes it), so a short mounted hop dismounts with part of it left.
        // A running hold outlasts the cooldown the cast itself starts: the aura lands a moment after
        // it, and releasing on the cooldown let the engage swing and break the Stealth just cast.
        if (cooldownMs > int64(HOLD_MS - 500))
            return decline();
        holds[bot->GetGUID()] = { target->GetGUID(), now };
        BotEvent("Combat", "target", "stealth_hold").Bot(bot).Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("distance", bot->GetDistance(target)).Int("cooldown_ms", cooldownMs).UInt("hold_ms", HOLD_MS).Emit();
        return true;
    }
    return getMSTimeDiff(it->second.second, now) < HOLD_MS;
}

bool BotAI::StealthHoldsMelee(Player* bot, Unit* target)
{
    static std::mutex lock;
    static std::unordered_map<ObjectGuid, uint32> inRangeSince;
    std::lock_guard<std::mutex> guard(lock);

    if (!bot || bot->GetClass() != CLASS_ROGUE || !bot->HasAuraType(SPELL_AURA_MOD_STEALTH))
    {
        if (bot)
            inRangeSince.erase(bot->GetGUID());
        return false;
    }
    if (!target || !bot->IsWithinMeleeRange(target))
    {
        inRangeSince.erase(bot->GetGUID());
        return true;
    }
    uint32 const now = getMSTime();
    auto it = inRangeSince.emplace(bot->GetGUID(), now).first;
    return getMSTimeDiff(it->second, now) < 2500;
}

bool BotAI::InGhostWolf(Player const* bot)
{
    return bot && bot->HasAura(BOT_SPELL_GHOST_WOLF);
}

void BotAI::LeaveGhostWolf(Player* bot)
{
    if (bot)
        bot->RemoveAurasDueToSpell(BOT_SPELL_GHOST_WOLF);
}

void BotAI::EngageTarget(Player* bot, Unit* target, MoveOwner asker, char const* caller)
{
    // A passenger whose seat cannot attack (VEHICLE_SEAT_FLAG_CAN_ATTACK unset: Crowley's Horse seat 5106)
    // has only the vehicle's spells, as a player there has; `Unit::Attack` does not check the seat, and the melee
    // swing from the horse drew every Bloodfang Stalker on the 14212 ride onto the rider.
    if (Vehicle* const vehicle = bot->GetVehicle())
        if (VehicleSeatEntry const* const seat = vehicle->GetSeatForPassenger(bot); !seat || !seat->HasFlag(VEHICLE_SEAT_FLAG_CAN_ATTACK))
            return;

    // A bot in the air on a flight leg does not drop out of it to fight: a player flying over a creature that aggroes
    // flies on and fights where it lands. The dismount below would drop the bot out of the sky, short of the leg's target.
    if (BotTravelMgr::OnFlightLeg(bot))
        return;

    // A mounted player cannot start an attack at all (`Unit::Attack` returns false
    // while `IsMounted()`); the client dismounts when the player attacks.
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    // Only the tank opens in a dungeon run (`BotDungeonMgr::OpenAllowed`).
    if (!sBotDungeonMgr->OpenAllowed(bot, target, "engage"))
        return;

    // A shaman that commits to a fight leaves Ghost Wolf, as its player does before the first cast: the form refuses
    // every not-while-shapeshifted spell, the opener included. The form stays on while the bot breaks off or retreats.
    if (InGhostWolf(bot) && !sBotQuestMgr->IsRetreating(bot) && !sBotQuestMgr->IsLeaving(bot))
    {
        BotEvent("Combat", "rotation", "cast").Bot(bot).Str("what", "unshift").UInt("form", uint32(bot->GetShapeshiftForm()))
            .Str("by", "engage").Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("distance", bot->GetDistance(target)).Emit();
        LeaveGhostWolf(bot);
    }

    // The bot's own attack (`Combat.rotation.engage` started_by=bot).
    NoteBotEngage(bot, target);

    // A rogue that rode up to its target is out of combat and unstealthed here; the
    // `Attack` below puts it in combat and kills the Stealth rule for the whole fight. Walk in
    // without attacking until the next rotation tick has cast Stealth (bounded, once per target).
    if (HoldsEngageForStealth(bot, target))
    {
        ChaseForEngage(bot, target, 0.0f, asker, caller);
        return;
    }

    float const standOff = ResolveEngageStandOff(bot);

    bot->Attack(target, !StealthHoldsMelee(bot, target));
    ChaseForEngage(bot, target, standOff, asker, caller);
}

void BotAI::ResolvePartySightRoles(Player*& healer, Player*& tank) const
{
    healer = nullptr;
    tank = nullptr;
    Group* const group = me->GetGroup();
    if (!group)
        return;
    // The party's tank (`BotLfgMgr::IsPartyTank`) and healer (the member `ResolveCombatPosture` puts in the healer
    // posture), alive and on the bot's map; the first of each.
    for (GroupReference const& reference : group->GetMembers())
        if (Player* member = reference.GetSource())
            if (member != me && member->IsAlive() && member->IsInMap(me))
            {
                if (!tank && sBotLfgMgr->IsPartyTank(member))
                    tank = member;
                else if (!healer && HoldsHealerPosture(member))
                    healer = member;
            }
}

void BotAI::TrackPartySight(uint32 now)
{
    if (!sBotEventLog->Enabled())
        return;

    // A damage dealer (not the tank, not the healer) in combat in an instance, in a group.
    bool eligible = me->IsAlive() && me->IsInCombat() && me->GetGroup() && me->GetMap()->IsDungeon();
    if (eligible && !_partySight.Active)
        eligible = !sBotLfgMgr->IsPartyTank(me) && !HoldsHealerPosture(me);
    if (eligible && _partySight.Active && now < _partySight.NextMs)
        return;

    char const* what = nullptr;
    if (!eligible)
    {
        if (!_partySight.Active)
            return;
        what = "end";
    }
    _partySight.NextMs = now + BOT_PARTY_SIGHT_MS;

    Player* healer = nullptr;
    Player* tank = nullptr;
    ResolvePartySightRoles(healer, tank);
    Unit* const victim = me->GetVictim();
    Map const* const map = me->GetMap();
    float const x = me->GetPositionX(), y = me->GetPositionY(), z = me->GetPositionZ();
    float const ez = BotSteer::EyeZ(map, me->GetPhaseShift(), x, y, z, me->GetCollisionHeight());
    int32 const healerLos = healer ? (BotEyesMeet(map, me->GetPhaseShift(), x, y, ez, healer) ? 1 : 0) : 0;
    int32 const tankLos = tank ? (BotEyesMeet(map, me->GetPhaseShift(), x, y, ez, tank) ? 1 : 0) : 0;
    int32 const victimLos = victim ? (BotEyesMeet(map, me->GetPhaseShift(), x, y, ez, victim) ? 1 : 0) : 0;

    if (!what)
    {
        if (!_partySight.Active)
            what = "start";
        else if (healerLos != _partySight.HealerLos || tankLos != _partySight.TankLos || victimLos != _partySight.VictimLos)
            what = "change";
        else
            return;
    }

    BotEvent("Combat", "spacing", "party_sight").Bot(me).Str("what", what)
        .Str("healer", healer ? healer->GetName() : std::string("none")).UInt("healer_los", uint32(healerLos))
        .Real("healer_yd", healer ? me->GetExactDist(healer) : 0.0f)
        .Str("tank", tank ? tank->GetName() : std::string("none")).UInt("tank_los", uint32(tankLos))
        .Real("tank_yd", tank ? me->GetExactDist(tank) : 0.0f)
        .Str("victim", victim ? victim->GetName() : std::string("none")).UInt("victim_los", uint32(victimLos))
        .Real("victim_yd", victim ? me->GetExactDist(victim) : 0.0f)
        .Real("x", x).Real("y", y).Real("z", z).Emit();

    _partySight.Active = eligible;
    _partySight.HealerLos = healerLos;
    _partySight.TankLos = tankLos;
    _partySight.VictimLos = victimLos;
}

bool BotAI::TakeBandLineOfSight(Unit* target, float maxRange)
{
    _nextBandLosMs = getMSTime() + BOT_COMBAT_BAND_RETRY_MS;

    PathGenerator path(me);
    if (!path.CalculatePath(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), false)
        || (path.GetPathType() & PATHFIND_NOPATH))
        return false;

    // Walk the path from the bot in 1 yd steps; the first point inside the band's far edge that the
    // target sees is the stand. The target's own spot always sees itself, so a path that reaches it
    // ends with a stand.
    Movement::PointsArray const& points = path.GetPath();
    G3D::Vector3 stand;
    bool found = false;
    for (size_t i = 1; i < points.size() && !found; ++i)
    {
        G3D::Vector3 const from = points[i - 1];
        G3D::Vector3 const to = points[i];
        float const length = (to - from).length();
        uint32 const steps = std::max<uint32>(1, uint32(std::ceil(length)));
        for (uint32 step = 1; step <= steps; ++step)
        {
            G3D::Vector3 const at = from + (to - from) * (float(step) / float(steps));
            if (target->GetExactDist(at.x, at.y, at.z) > maxRange)
                continue;
            if (target->IsWithinLOS(at.x, at.y, at.z))
            {
                stand = at;
                found = true;
                break;
            }
        }
    }
    if (!found)
        return false;

    float const standRange = target->GetExactDist(stand.x, stand.y, stand.z);
    // One yard inside the stand, so the band's own too-close test does not fire on arrival.
    _bandLosMinRange = std::max(0.0f, standRange - 1.0f);
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "take_line_of_sight").Str("target", target->GetName())
        .UInt("entry", target->GetEntry()).Real("from_yd", me->GetDistance(target)).Real("stand_yd", standRange)
        .Real("walk_yd", me->GetExactDist(stand.x, stand.y, stand.z)).Emit();
    {
        float dx = stand.x, dy = stand.y, dz = stand.z;
        BotEncounter::DetourFor(me, dx, dy, dz);
        if (MayMove(MoveOwner::Stand, "interference_stand"))
            me->GetMotionMaster()->MovePoint(0, dx, dy, dz);
    }
    return true;
}

bool BotAI::InterferenceRefusesCasts(Unit const* target, uint32& auraId) const
{
    // The same four loops as `Spell::CheckCast` for a non-melee spell without SPELL_ATTR2_IGNORE_LINE_OF_SIGHT.
    auraId = 0;
    if (!target || target == me)
        return false;
    // `Spell::CheckCast` asks `IsFriendlyTo` of the aura's caster; an aura whose caster is gone is no friend here.
    auto hostileCaster = [this](AuraEffect const* effect)
    {
        Unit const* const caster = effect->GetCaster();
        return !caster || !me->IsFriendlyTo(caster);
    };
    for (AuraEffect const* effect : me->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ENEMY_TARGETING))
        if (hostileCaster(effect) && !target->HasAura(effect->GetId(), effect->GetCasterGUID()))
            return auraId = effect->GetId(), true;
    for (AuraEffect const* effect : target->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ENEMY_TARGETING))
        if (hostileCaster(effect) && !me->HasAura(effect->GetId(), effect->GetCasterGUID()))
            return auraId = effect->GetId(), true;
    for (AuraEffect const* effect : me->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ALL_TARGETING))
        if (!target->HasAura(effect->GetId(), effect->GetCasterGUID()))
            return auraId = effect->GetId(), true;
    for (AuraEffect const* effect : target->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ALL_TARGETING))
        if (!me->HasAura(effect->GetId(), effect->GetCasterGUID()))
            return auraId = effect->GetId(), true;
    return false;
}

bool BotAI::InterferencePresent(Unit const* target) const
{
    for (Unit const* unit : { static_cast<Unit const*>(me), target })
    {
        if (!unit)
            continue;
        if (!unit->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ALL_TARGETING).empty())
            return true;
        for (AuraEffect const* effect : unit->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ENEMY_TARGETING))
        {
            Unit const* const caster = effect->GetCaster();
            if (!caster || !me->IsFriendlyTo(caster))
                return true;
        }
    }
    return false;
}

void BotAI::ReleaseInterferenceClose(char const* reason, Unit const* target)
{
    if (_interferenceTarget.IsEmpty())
        return;
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "interference_release").Str("reason", reason)
        .Str("target", target ? target->GetName() : std::string("none")).UInt("entry", target ? target->GetEntry() : 0)
        .UInt("aura_id", _interferenceAuraId).Real("distance", target ? me->GetDistance(target) : -1.0f).Emit();
    _interferenceTarget.Clear();
    _interferenceAuraId = 0;
    _nextInterferenceMoveMs = 0;
}

bool BotAI::InterferenceCloseKeeps(WorldObject const* source) const
{
    if (_interferenceTarget.IsEmpty() || !source)
        return false;
    if (source->GetGUID() == _interferenceTarget)
        return true;
    AreaTrigger const* const areaTrigger = source->ToAreaTrigger();
    return areaTrigger && areaTrigger->GetCasterGuid() == _interferenceTarget;
}

bool BotAI::UpdateInterferenceClose(Unit* target)
{
    if (!_interferenceTarget.IsEmpty() && _interferenceTarget != target->GetGUID())
        ReleaseInterferenceClose("target_changed", ObjectAccessor::GetUnit(*me, _interferenceTarget));

    uint32 auraId = 0;
    bool const refused = InterferenceRefusesCasts(target, auraId);
    if (_interferenceTarget.IsEmpty())
    {
        if (!refused)
            return false;
        _interferenceTarget = target->GetGUID();
        _interferenceAuraId = auraId;
        _nextInterferenceMoveMs = 0;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "interference_close").Str("target", target->GetName())
            .UInt("entry", target->GetEntry()).UInt("aura_id", auraId).Real("distance", me->GetDistance(target))
            .Bool("bot_has_aura", me->HasAura(auraId)).Bool("target_has_aura", target->HasAura(auraId)).Emit();
    }
    else if (!refused && !InterferencePresent(target))
    {
        ReleaseInterferenceClose("aura_gone", target);
        return false;
    }

    // A player's cast is broken by its own movement, so a close is not issued over a cast in progress;
    // the installed chase is not re-issued while it holds this target (`MoveChase` restarts the generator).
    MotionMaster* const motion = me->GetMotionMaster();
    AbstractFollower const* const chase = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE
        ? dynamic_cast<AbstractFollower const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE))
        : nullptr;
    bool const chasingTarget = chase && chase->GetTarget() == target;
    float const range = me->GetDistance(target);
    uint32 const now = getMSTime();
    bool const stuck = range > BOT_INTERFERENCE_CLOSE_YARDS + CONTACT_DISTANCE && me->IsStopped();
    if (!_faceHold.Active && !me->HasUnitState(UNIT_STATE_CASTING) && now >= _nextInterferenceMoveMs
        && (!chasingTarget || stuck))
    {
        if (MayMove(MoveOwner::Assist, "interference_close") && !BotSteer::SteerBeyondHorizon(me, target, "chase"))
            motion->MoveChase(target, ChaseRange(0.0f, BOT_INTERFERENCE_CLOSE_YARDS));
        _nextInterferenceMoveMs = now + BOT_COMBAT_BAND_RETRY_MS;
    }
    return true;
}

Player* BotAI::ResolveHealerSpotAnchor(Unit* target, char const*& role) const
{
    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;

    // The party's tank (`BotLfgMgr::IsPartyTank`, the role `ResolveCombatPosture` puts in melee), alive and
    // on the healer's map.
    for (GroupReference const& reference : group->GetMembers())
        if (Player* member = reference.GetSource())
            if (member != me && member->IsAlive() && member->IsInMap(me) && sBotLfgMgr->IsPartyTank(member))
            {
                role = "tank";
                return member;
            }

    // No live tank: the member the enemy is attacking is the one that needs the heals.
    if (Unit* const victim = target->GetVictim())
        if (Player* const member = victim->ToPlayer())
            if (member != me && member->IsAlive() && member->IsInMap(me) && member->GetGroup() == group)
            {
                role = "victim";
                return member;
            }

    return nullptr;
}

bool BotAI::PickHealerSpot(Player* anchor, char const* role, Unit* target, char const* reason)
{
    float const healRange = sBotRotationMgr->HealRange(me);
    float const ring = std::clamp(sConfigMgr->GetFloatDefault("Bot.Heal.SpotDistance", 15.0f), 5.0f, healRange - 3.0f);
    BotSpotPicker picker(me);

    // The enemy whose front the spot keeps out of and whose sight lets damage rows fill the gaps: the anchor's
    // victim, else the healer's own target.
    Unit* enemy = anchor->GetVictim();
    if (!enemy || !enemy->IsAlive())
        enemy = target;

    Group* const group = me->GetGroup();
    std::vector<Player*> members;
    if (group)
        for (GroupReference const& reference : group->GetMembers())
            if (Player* member = reference.GetSource())
                if (member != me && member->IsAlive() && member->IsInMap(me))
                    members.push_back(member);

    // Line of sight between the healer standing at (x, y, z) and \a unit, at both units' eye heights and
    // in both directions (a model's back faces can hide a ray one way only); M2s ignored as spells do.
    auto sees = [&](Unit const* unit, float x, float y, float z) { return picker.Sees(unit, x, y, z); };

    std::vector<Unit*> threats;
    for (Unit* attacker : me->getAttackers())
        if (attacker->IsAlive())
            threats.push_back(attacker);
    if (enemy && enemy->IsAlive() && std::find(threats.begin(), threats.end(), enemy) == threats.end())
        threats.push_back(enemy);
    auto meleeOn = [&](float x, float y, float z)
    {
        uint32 n = 0;
        for (Unit* threat : threats)
            if (threat->GetVictim() == me
                && threat->GetExactDist(x, y, z) <= threat->GetCombatReach() + me->GetCombatReach() + BOT_HEALER_SPOT_MELEE_MARGIN)
                ++n;
        return n;
    };

    struct Candidate
    {
        float X, Y, Z;
        bool Frontal;
        uint32 MembersSeen;
        uint32 RingOff;
        bool EnemySeen;
        uint32 Melee;
        float Straight;
        float Walk;
        bool Current;
    };
    std::vector<Candidate> candidates;

    uint32 crowded = 0;
    auto consider = [&](float x, float y, float z, bool current)
    {
        if (anchor->GetExactDist(x, y, z) > healRange || !sees(anchor, x, y, z) || picker.InTeleportTrigger(x, y, z))
            return;
        // Not on another member nor on the spot another member picked.
        if (SpotCrowded(me, x, y, BOT_STOP_SPREAD_YD, current))
        {
            ++crowded;
            return;
        }
        Candidate c{ x, y, z, false, 0, 0, false, 0, me->GetExactDist(x, y, z), current ? 0.0f : -1.0f, current };
        Position const at(x, y, z);
        c.Frontal = enemy && enemy != anchor && enemy->HasInArc(float(2.0 * M_PI / 3.0), &at);
        for (Player* member : members)
            if (member->GetExactDist(x, y, z) <= healRange && sees(member, x, y, z))
                ++c.MembersSeen;
        // Whole yards off the configured ring: the 10 and 20 yd rings are fallbacks for when the ring loses sight.
        c.RingOff = uint32(std::lround(std::fabs(anchor->GetExactDist(x, y, z) - ring)));
        c.EnemySeen = enemy && enemy->GetExactDist(x, y, z) <= healRange && sees(enemy, x, y, z);
        c.Melee = meleeOn(x, y, z);
        candidates.push_back(c);
    };

    // Where the healer stands now is a candidate too (walk 0): a spot as good as any other is kept.
    if (me->GetExactDist(anchor) >= 5.0f)
        consider(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), true);

    uint32 rings = 0;
    for (float radius : { ring, ring - 5.0f, ring + 5.0f })
    {
        if (radius < 5.0f || radius > healRange - 3.0f)
            continue;
        ++rings;
        // The ring's bearings turned by a random phase drawn once per pick, and each point a random distance
        // off the ring, so two members picking round one anchor do not land on one fixed bearing's point.
        float const phase = frand(0.0f, float(2.0 * M_PI) / float(BOT_HEALER_SPOT_BEARINGS));
        for (uint32 i = 0; i < BOT_HEALER_SPOT_BEARINGS; ++i)
        {
            float const angle = phase + float(i) * float(2.0 * M_PI) / float(BOT_HEALER_SPOT_BEARINGS);
            float x, y, z;
            if (!picker.Ground(anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(),
                    radius + frand(-BOT_SPOT_RING_JITTER_YD, BOT_SPOT_RING_JITTER_YD), angle, x, y, z))
                continue;
            consider(x, y, z, false);
        }
    }

    // Out of the enemy's front first, then: more members seen, the smaller distance off the configured ring
    // (Bot.Heal.SpotDistance; the rings either side only win when the ring loses sight or members), the enemy
    // seen (damage rows fill the gaps), the shorter walk, no mob in melee. Walk is the straight line until a
    // path is calculated.
    auto better = [](Candidate const& a, Candidate const& b)
    {
        if (a.Frontal != b.Frontal)
            return !a.Frontal;
        if (a.MembersSeen != b.MembersSeen)
            return a.MembersSeen > b.MembersSeen;
        if (a.RingOff != b.RingOff)
            return a.RingOff < b.RingOff;
        if (a.EnemySeen != b.EnemySeen)
            return a.EnemySeen;
        // Whole yards, so walks within the same yard tie on a transitive key (`std::sort` needs a strict weak
        // ordering; a "within 1 yd" tolerance is not one).
        int32 const wa = int32(a.Walk >= 0.0f ? a.Walk : a.Straight);
        int32 const wb = int32(b.Walk >= 0.0f ? b.Walk : b.Straight);
        if (wa != wb)
            return wa < wb;
        return a.Melee < b.Melee;
    };

    // The best few get a real path: reachable on the navmesh, ending at the point, bounded in length and
    // not crossing a teleport trigger.
    Candidate const* pick = nullptr;
    std::vector<Candidate> pathed;
    uint32 tried = 0;
    picker.Pick(candidates, pathed, better, BOT_HEALER_SPOT_PATHS, tried);
    if (!pathed.empty())
        pick = &pathed.front();

    _nextHealerSpotMs = getMSTime() + BOT_HEALER_SPOT_REPICK_MS;
    if (!pick)
    {
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "healer_spot_none").Str("anchor", anchor->GetName())
            .Str("anchor_role", role).Str("reason", reason).UInt("candidates", uint32(candidates.size())).UInt("pathed", tried).Emit();
        _healerSpotValid = false;
        return false;
    }

    _healerSpotAnchor = anchor->GetGUID();
    _healerSpotAnchorPos = anchor->GetPosition();
    _healerSpot.Relocate(pick->X, pick->Y, pick->Z);
    _healerSpotValid = true;
    ClaimSpot(pick->X, pick->Y);
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "healer_spot").Str("anchor", anchor->GetName())
        .Str("anchor_role", role).Str("reason", reason).Real("tank_yd", anchor->GetExactDist(pick->X, pick->Y, pick->Z))
        .UInt("members_los", pick->MembersSeen).UInt("members", uint32(members.size()))
        .Str("enemy", enemy ? enemy->GetName() : std::string("none")).UInt("enemy_los", pick->EnemySeen ? 1 : 0)
        .UInt("frontal", pick->Frontal ? 1 : 0).UInt("melee", pick->Melee).Real("walk_yd", pick->Walk)
        .UInt("kept", pick->Current ? 1 : 0).UInt("candidates", uint32(candidates.size())).UInt("rings", rings).UInt("crowded", crowded)
        .Real("x", pick->X).Real("y", pick->Y).Real("z", pick->Z).Emit();
    return true;
}

bool BotAI::UpdateHealerSpot(Unit* target)
{
    char const* role = "";
    Player* const anchor = ResolveHealerSpotAnchor(target, role);
    if (!anchor)
    {
        _healerSpotValid = false;
        return false;
    }

    MotionMaster* const motion = me->GetMotionMaster();
    uint32 const now = getMSTime();
    // A cast or channel in progress is never moved (a player's own movement breaks it,
    // SPELL_FAILED_INTERRUPTED): neither a re-pick nor a walk starts until it ends.
    bool const casting = _faceHold.Active || me->HasUnitState(UNIT_STATE_CASTING) || me->IsNonMeleeSpellCast(false, false, true);

    if (!casting && now >= _nextHealerSpotMs)
    {
        char const* reason = nullptr;
        if (!_healerSpotValid)
            reason = "new";
        else if (_healerSpotAnchor != anchor->GetGUID())
            reason = "anchor_changed";
        else if (anchor->GetExactDist(_healerSpotAnchorPos) > BOT_HEALER_SPOT_ANCHOR_MOVE_YARDS)
            reason = "anchor_moved";
        else if (!me->GetMap()->isInLineOfSight(me->GetPhaseShift(), _healerSpot.GetPositionX(), _healerSpot.GetPositionY(),
                     _healerSpot.GetPositionZ() + me->GetCollisionHeight(), anchor->GetPositionX(), anchor->GetPositionY(),
                     anchor->GetPositionZ() + anchor->GetCollisionHeight(), LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2))
            reason = "lost_sight";
        else
            for (Unit* attacker : me->getAttackers())
                if (attacker->IsAlive() && attacker->GetVictim() == me
                    && me->GetExactDist(attacker) <= attacker->GetCombatReach() + me->GetCombatReach() + BOT_HEALER_SPOT_MELEE_MARGIN)
                {
                    reason = "melee";
                    break;
                }

        if (reason && !PickHealerSpot(anchor, role, target, reason))
            return false;
    }

    if (!_healerSpotValid)
        return false;

    // Walk to the spot, or stand on it. A move this branch installed is left alone while it runs; a chase
    // another path installed (the engage's stand-off) is replaced, and none starts during a cast.
    MovementGenerator const* const active = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    bool const ownMove = active && static_cast<void const*>(active) == _healerSpotMove
        && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && !me->movespline->Finalized();
    float const off = me->GetExactDist(_healerSpot);
    if (casting || ownMove)
        return true;
    if (off > BOT_HEALER_SPOT_ARRIVED_YARDS)
    {
        if (!MayMove(MoveOwner::Stand, "healer_spot"))
            return true;
        motion->MovePoint(0, _healerSpot);
        _healerSpotMove = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    }
    else if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
    {
        motion->Remove(CHASE_MOTION_TYPE);
        me->StopMoving();
    }
    return true;
}

bool BotAI::ResolveDpsSight(Unit* target, Player*& healer, Player*& tank, Position& healerAt, float& healerEye) const
{
    healer = nullptr;
    tank = nullptr;
    // In an instance, in a group, on a target another party member holds (a target on this bot is the band's
    // business: it walks the bot out of melee), with a live healer.
    if (!me->GetMap()->IsDungeon() || !me->GetGroup() || !target || !target->IsAlive())
        return false;
    Unit* const holder = target->GetVictim();
    if (!holder || holder == me)
        return false;
    ResolvePartySightRoles(healer, tank);
    // A melee healer is the party's healer itself; the member its melee spot has to see first is the
    // tank, the one it heals most (`PickMeleeDpsAngle` adds the rest of the party).
    if (IsMeleeHealer(me))
    {
        if (!tank)
            return false;
        healer = tank;
        healerAt = tank->GetPosition();
        healerEye = tank->GetCollisionHeight();
        return true;
    }
    if (!healer)
        return false;
    // A healer bot with a spot is tested where that spot is, not where it walks on the way to it: the damage
    // dealer's spot does not chase a healer mid-walk (and the two pickers do not answer each other's moves).
    healerAt = healer->GetPosition();
    if (BotAI const* const ai = dynamic_cast<BotAI const*>(healer->GetAI()))
        if (ai->_healerSpotValid)
            healerAt = ai->_healerSpot;
    healerEye = healer->GetCollisionHeight();
    return true;
}

void BotAI::NoteDpsSpotContext(Unit* target, Player* tank, Position const& healerAt)
{
    _dpsSpot.Has = true;
    _dpsSpot.Victim = target->GetGUID();
    _dpsSpot.VictimPos = target->GetPosition();
    _dpsSpot.HealerPos = healerAt;
    if (tank)
        _dpsSpot.TankPos = tank->GetPosition();
    _dpsSpot.NextMs = getMSTime() + BOT_HEALER_SPOT_REPICK_MS;
}

namespace
{
    bool EncounterSpotInHazard(Player* bot, std::vector<BotHazard::Hazard> const& hazards, BotEncounter::Policy const* policy,
        float x, float y, float margin = 1.0f);
}

namespace
{
    /// The point a stand walk to (x, y, z) moves to: the spot, or the rim waypoint of the encounter's no-go detour. A
    /// waypoint within a yard of the bot is no walk (the move ends in the tick it starts, every tick): the walk goes to
    /// the spot itself.
    void StandWalkDest(Player* bot, float& x, float& y, float& z, bool hazards = true)
    {
        float dx = x, dy = y, dz = z;
        if (BotEncounter::DetourFor(bot, dx, dy, dz, hazards)
            && (bot->GetExactDist2d(dx, dy) >= 1.0f || BotEncounter::FrontShapeHeld(bot)))
        {
            x = dx;
            y = dy;
            z = dz;
        }
    }
}

bool BotAI::UpdateStandSpot(Unit* target, CombatPosture posture)
{
    // In an instance, in a group, on a living target; elsewhere the healer's tank-anchored spot and the band run.
    if (!me->GetMap()->IsDungeon() || !me->GetGroup() || !target || !target->IsAlive())
    {
        _stand = StandSpot();
        return false;
    }
    // The healer's tank-anchored spot is not held in here: a damage dealer reads the healer where it stands
    // (`ResolveDpsSight`), and the spot would otherwise be re-taken the tick this rule lets go.
    _healerSpotValid = false;

    // A straight walk off a navmesh island runs to its end before the encounter's arc stand paths the bot again: that
    // path, from the island, ends where the bot stands.
    if (_stand.IslandExit && _stand.Move)
    {
        MotionMaster* const motion = me->GetMotionMaster();
        if (static_cast<void const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE)) == _stand.Move
            && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && !me->movespline->Finalized())
            return true;
        _stand.IslandExit = false;
    }

    // An encounter's arc round its no-go disk is the stand while it reaches the target.
    if (UpdateEncounterRoleStand(target, posture))
    {
        _stand = StandSpot();
        return true;
    }
    BotEncounter::NoGo noGo;
    bool const noGoOn = BotEncounter::ActiveNoGo(me, noGo);

    MotionMaster* const motion = me->GetMotionMaster();
    uint32 const now = getMSTime();

    // A walk this rule installed runs to its end (compared by identity, like the healer spot's).
    MovementGenerator const* const active = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    // A point move left idle (a cast stopped it, another layer re-launched its spline and it ended) is not a walk.
    if (_stand.Move && active && static_cast<void const*>(active) == _stand.Move
        && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && !me->movespline->Finalized())
        return true;
    // How the last walk ended: at its spot, or cut short by another movement layer, a cast or a root.
    if (_stand.Move)
    {
        bool const replaced = !active || static_cast<void const*>(active) != _stand.Move;
        float const leftYd = std::hypot(me->GetPositionX() - _stand.MoveX, me->GetPositionY() - _stand.MoveY);
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "stand_walk_end").Str("target", target->GetName())
            .Bool("replaced", replaced).UInt("active_type", uint32(motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE)))
            .Bool("finalized", me->movespline->Finalized()).Bool("launched", _stand.Launched).Bool("for_victim", _stand.ForVictim)
            .Real("left_yd", leftYd).UInt("walked_ms", getMSTimeDiff(_stand.MoveStartMs, getMSTime()))
            .Bool("rooted", me->HasUnitState(UNIT_STATE_ROOT) || me->HasAuraType(SPELL_AURA_MOD_ROOT) || me->HasAuraType(SPELL_AURA_MOD_ROOT_2))
            .Bool("casting", me->HasUnitState(UNIT_STATE_CASTING)).Bool("face_hold", _faceHold.Active)
            .Real("victim_yd", me->GetExactDist(target)).UInt("legs", _stand.Legs).Emit();
        // A walk back into the victim's reach that ended short of its spot with nothing else moving the bot (the detour
        // round the encounter's no-go disk ends each leg at a rim waypoint) goes on to the spot at once, not after the
        // stand's next miss and pick.
        MovementGeneratorType const activeType = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        constexpr uint8 StandWalkMaxLegs = 8;
        if (_stand.ForVictim && leftYd > 2.0f && _stand.Legs < StandWalkMaxLegs
            && (activeType == IDLE_MOTION_TYPE || activeType == MAX_MOTION_TYPE)
            && !me->HasUnitState(UNIT_STATE_CASTING | UNIT_STATE_ROOT | UNIT_STATE_STUNNED) && !_faceHold.Active
            && !me->IsNonMeleeSpellCast(false, false, true))
        {
            float dx = _stand.MoveX, dy = _stand.MoveY, dz = _stand.MoveZ;
            StandWalkDest(me, dx, dy, dz);
            if (MayMove(MoveOwner::Stand, "stand_spot"))
                motion->MovePoint(0, dx, dy, dz);
            _stand.Move = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
            _stand.MoveStartMs = getMSTime();
            _stand.IslandExit = false;
            ++_stand.Legs;
            return true;
        }
    }
    _stand.Move = nullptr;
    _stand.ForVictim = false;
    _stand.IslandExit = false;
    _stand.Legs = 0;

    // It stands where it is: neither the follow (which walks it after the tank into the pack) nor a chase another
    // layer installed (the band's, the engage's) carries it on.
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
    {
        motion->Remove(CHASE_MOTION_TYPE);
        me->StopMoving();
    }
    StopFollow();

    if (now < _stand.NextTestMs)
        return true;
    _stand.NextTestMs = now + BOT_STAND_TEST_MS;

    // The units the stand has to see and reach. A damage dealer: its victim, at the rotation's longest spell range,
    // and the party healer, at the healer's heal reach. The healer: the tank (or the member the target attacks) and
    // every other member it is about to heal (below `BOT_STAND_HURT_PCT`), at its own heal reach (`HealRange`).
    bool const healerPosture = posture == CombatPosture::Healer;
    Player* healer = nullptr;
    Player* tank = nullptr;
    ResolvePartySightRoles(healer, tank);
    float const healRange = sBotRotationMgr->HealRange(healerPosture || !healer ? me : healer);
    char const* anchorRole = "tank";
    Player* anchor = nullptr;
    float spellRange = healRange;
    struct Need
    {
        Unit* U;
        float Range;
        char const* Name;
    };
    std::vector<Need> needs;
    // A raid healer's hurt members are counted, not required: in a raid-wide damage fight nearly every member is hurt,
    // and no spot sees and reaches twenty of them at once. The stand needs the anchor; among the spots that hold it,
    // the one that misses the fewest of the most hurt members wins.
    bool const raidHealer = healerPosture && me->GetGroup()->isRaidGroup();
    std::vector<Need> softNeeds;
    if (healerPosture)
    {
        anchor = ResolveHealerSpotAnchor(target, anchorRole);
        if (anchor)
            needs.push_back({ anchor, healRange, anchorRole });
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* member = reference.GetSource())
                    if (member != me && member != anchor && member->IsAlive() && member->IsInMap(me)
                        && member->GetHealthPct() < BOT_STAND_HURT_PCT)
                        (raidHealer ? softNeeds : needs).push_back({ member, healRange, "member" });
        if (softNeeds.size() > BOT_RAID_STAND_SOFT_NEEDS)
        {
            std::partial_sort(softNeeds.begin(), softNeeds.begin() + BOT_RAID_STAND_SOFT_NEEDS, softNeeds.end(),
                [](Need const& a, Need const& b) { return a.U->GetHealthPct() < b.U->GetHealthPct(); });
            softNeeds.resize(BOT_RAID_STAND_SOFT_NEEDS);
        }
    }
    else
    {
        spellRange = PostureReach(me, CombatPosture::Ranged);
        needs.push_back({ target, spellRange, "victim" });
        // A walking add of the encounter rises across the hall from the raid: a stand that also keeps the healer in
        // reach has no point in the add's casting reach, and its dealer would cast at it only once it is at the
        // boss's home. Its barrier is broken in seconds and the dealer goes back to the boss.
        if (healer && !BotEncounter::IsWalkingSpreadAdd(target))
            needs.push_back({ healer, healRange, "healer" });
    }

    // In a boss encounter the stand is a spot in the bot's own band of the target - its heal reach for the
    // healer, its casting reach for a damage dealer, no nearer than BOT_COMBAT_BAND_MIN of it. Members stand together
    // (players have no collision; soaks and stacked healing need it): only the exact point of another member or its
    // claimed spot (BOT_STOP_SPREAD_YD) is refused. Trash keeps the ordinary stand.
    bool const bossFight = InBossEncounter(me, target);
    // ... and inside the boss's `bot_boss_arena` row when it has one.
    float arenaX = 0.0f, arenaY = 0.0f, arenaRadius = 0.0f;
    bool const hasArena = bossFight && ResolveBossArena(me, target, arenaX, arenaY, arenaRadius);
    float const bandMax = healerPosture ? healRange : spellRange;
    // A walking add of the encounter (a Restless Amani under its barrier) walks at the raid to reach the boss's home: a
    // band around it would send its dealers walking away from it, out of every cast, for the whole walk.
    float const bandMin = bossFight && KeepsCombatBand(target) && !BotEncounter::IsWalkingSpreadAdd(target)
        ? bandMax * BOT_COMBAT_BAND_MIN : 0.0f;
    float const spread = BOT_STOP_SPREAD_YD;
    // The stand's distance to a boss at its first tick on it and 30 s later (the run's tally reads both).
    if (bossFight)
    {
        if (_bossSampleVictim != target->GetGUID())
        {
            _bossSampleVictim = target->GetGUID();
            _bossSampleStartMs = now;
            _bossSampleStage = 0;
        }
        uint32 const since = getMSTimeDiff(_bossSampleStartMs, now);
        if (_bossSampleStage == 0 || (_bossSampleStage == 1 && since >= 30000))
        {
            float nearestMember = -1.0f;
            if (Group* const group = me->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player* const member = reference.GetSource())
                        if (member != me && member->IsAlive() && member->IsInMap(me))
                            if (float const yd = me->GetExactDist2d(member); nearestMember < 0.0f || yd < nearestMember)
                                nearestMember = yd;
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "boss_stand_sample").Str("posture", healerPosture ? "healer" : "ranged")
                .UInt("entry", target->GetEntry()).UInt("at_s", _bossSampleStage ? 30 : 0).Real("victim_yd", me->GetExactDist2d(target))
                .Real("band_min", bandMin).Real("band_max", bandMax).Real("spread", spread).Real("nearest_member_yd", nearestMember)
                .Bool("arena", hasArena).Real("arena_yd", hasArena ? std::hypot(me->GetPositionX() - arenaX, me->GetPositionY() - arenaY) : 0.0f)
                .Real("arena_radius", arenaRadius).Emit();
            ++_bossSampleStage;
        }
    }

    BotSpotPicker picker(me);
    Unit* lostUnit = nullptr;
    char const* lost = "";
    // In an encounter with a no-go disk the floor fills with lasting areas (a Latent Cultist's): a stand in one is a miss.
    std::vector<BotHazard::Hazard> const standHazards = noGoOn ? BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE)
        : std::vector<BotHazard::Hazard>();
    // What a stand at (x, y, z) misses - "out_of_range" or "lost_sight" of the unit it names in `lost` - or nullptr.
    // \a margin is taken off every range (a candidate point keeps it, so a step of the unit does not undo the move).
    bool bandOn = true;
    auto misses = [&](float x, float y, float z, float margin) -> char const*
    {
        if (noGoOn && BotEncounter::InsideNoGo(noGo, x, y, me->GetCombatReach() + 1.0f))
        {
            lostUnit = target;
            lost = "no_go";
            return "inside_no_go";
        }
        if (noGoOn && EncounterSpotInHazard(me, standHazards, noGo.Rule, x, y))
        {
            lostUnit = target;
            lost = "hazard";
            return "in_hazard";
        }
        if (bandOn && bandMin > 0.0f && target->GetExactDist2d(x, y) < bandMin - (margin > 0.0f ? 0.0f : 1.0f))
        {
            lostUnit = target;
            lost = "band";
            return "inside_band";
        }
        if (hasArena && std::hypot(x - arenaX, y - arenaY) > arenaRadius + (margin > 0.0f ? 0.0f : 1.0f))
        {
            lostUnit = target;
            lost = "arena";
            return "outside_arena";
        }
        for (Need const& need : needs)
        {
            char const* miss = need.U->GetExactDist(x, y, z) > need.Range - margin ? "out_of_range"
                : !picker.Sees(need.U, x, y, z) ? "lost_sight" : nullptr;
            if (miss)
            {
                lostUnit = need.U;
                lost = need.Name;
                return miss;
            }
        }
        return nullptr;
    };

    // The raid healer's count: the members of `softNeeds` a stand at (x, y, z) misses (out of reach or out of sight).
    auto softMisses = [&](float x, float y, float z, float margin, Unit** first) -> uint32
    {
        uint32 n = 0;
        for (Need const& need : softNeeds)
            if (need.U->GetExactDist(x, y, z) > need.Range - margin || !picker.Sees(need.U, x, y, z))
            {
                if (first && !n)
                    *first = need.U;
                ++n;
            }
        return n;
    };

    float const meX = me->GetPositionX(), meY = me->GetPositionY(), meZ = me->GetPositionZ();
    char const* reason = misses(meX, meY, meZ, 0.0f);
    // A stand on another member's exact point (the higher guid of two moves) or on another member's picked spot is a miss.
    if (!reason && SpotCrowded(me, meX, meY, spread, true))
    {
        reason = "crowded";
        lost = "crowded";
        lostUnit = nullptr;
    }
    // The raid healer's own stand: what it misses with the band off (the score a new spot has to beat), and a miss of a
    // counted member is a miss too.
    uint32 currentSoft = 0;
    bool currentRelaxedHolds = false;
    if (raidHealer)
    {
        Unit* firstSoft = nullptr;
        currentSoft = softMisses(meX, meY, meZ, 0.0f, &firstSoft);
        char const* const savedLost = lost;
        Unit* const savedUnit = lostUnit;
        bandOn = false;
        currentRelaxedHolds = !misses(meX, meY, meZ, 0.0f) && !SpotCrowded(me, meX, meY, spread, true);
        bandOn = true;
        lost = savedLost;
        lostUnit = savedUnit;
        if (!reason && currentSoft)
        {
            reason = "lost_sight";
            lost = "member";
            lostUnit = firstSoft;
        }
        // Holding the anchor and every counted member, the stand is kept even inside the band.
        if (reason && currentRelaxedHolds && !currentSoft)
            reason = nullptr;
    }
    if (!reason)
    {
        _stand.MissSinceMs = 0;
        return true;
    }
    if (!_stand.MissSinceMs)
        _stand.MissSinceMs = now;
    // The miss has to last (a mob running in, a member passing a pillar), and no walk starts during a cast or a
    // facing hold (a player's own movement breaks the cast). Auto Shot is not such a cast: it stays the current
    // autorepeat spell for the whole fight, out of range too, and a walk does not cancel it.
    // A boss encounter's band or arena miss is a mechanic to meet - it does not wait for a cast.
    bool const bossMiss = bossFight && (reason == std::string_view("inside_band")
        || reason == std::string_view("outside_arena"));
    // A bot on a navmesh island (a ledge a straight spline carried it onto: no walk from its stand reaches the target,
    // the encounter's boss nor the two nearest members) steps off at once: the miss does not pass on its own and the
    // cast does not wait. The test is kept for a second while the bot stays within a yard.
    bool islandMiss = false;
    if (bossFight && now >= _stand.NextPickMs)
    {
        if (!_stand.IslandTestMs || getMSTimeDiff(_stand.IslandTestMs, now) >= 1000
            || std::hypot(meX - _stand.IslandTestX, meY - _stand.IslandTestY) > 1.0f)
        {
            _stand.IslandTestMs = now ? now : 1;
            _stand.IslandTestX = meX;
            _stand.IslandTestY = meY;
            _stand.OnIsland = true;
            std::vector<Unit*> refs{ target, noGoOn ? static_cast<Unit*>(noGo.Boss) : nullptr };
            std::vector<std::pair<float, Player*>> members;
            if (Group* const group = me->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player* const member = reference.GetSource())
                        if (member != me && member->IsAlive() && member->IsInMap(me) && me->GetExactDist2d(member) < 40.0f)
                            members.push_back({ me->GetExactDist2d(member), member });
            std::sort(members.begin(), members.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
            for (size_t i = 0; i < members.size() && i < 2; ++i)
                refs.push_back(members[i].second);
            uint32 tested = 0;
            for (Unit* const ref : refs)
            {
                if (!ref || !ref->IsInMap(me))
                    continue;
                ++tested;
                PathGenerator back(me);
                if (back.CalculatePath(meX, meY, meZ, ref->GetPositionX(), ref->GetPositionY(), ref->GetPositionZ(), false)
                    && !(back.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_NOT_USING_PATH)))
                {
                    _stand.OnIsland = false;
                    break;
                }
            }
            if (!tested)
                _stand.OnIsland = false;
        }
        islandMiss = _stand.OnIsland;
    }
    if (!islandMiss && (getMSTimeDiff(_stand.MissSinceMs, now) < BOT_STAND_MISS_GRACE_MS || now < _stand.NextPickMs
        || (!bossMiss && (_faceHold.Active || me->HasUnitState(UNIT_STATE_CASTING) || me->IsNonMeleeSpellCast(false, false, true)))))
        return true;
    if (islandMiss && (me->HasUnitState(UNIT_STATE_CASTING) || me->IsNonMeleeSpellCast(false, false, true)))
        me->InterruptNonMeleeSpells(false);
    Unit* const lostNow = lostUnit;
    char const* const lostName = lost;

    // The resting creatures around: alive, hostile to the bot, out of combat (so not in the party's fight), and
    // able to aggro. A point inside one's aggro radius (`Creature::GetAttackDistance`) plus a margin is rejected.
    struct RestingCheck
    {
        Player* Bot;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && !creature->IsInCombat() && !creature->HasReactState(REACT_PASSIVE)
                && creature->IsHostileTo(Bot) && Bot->IsValidAttackTarget(creature);
        }
    } check{ me };
    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(me->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(me->GetPositionX(), me->GetPositionY(), me->GetMap(), searcher, BOT_STAND_RESTING_SEARCH_YARDS);
    struct Resting
    {
        Creature* C;
        float Radius;
        bool AroundMe;
    };
    std::vector<Resting> resting;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        float const radius = creature->GetAttackDistance(me) + BOT_STAND_RESTING_MARGIN_YARDS;
        resting.push_back({ creature, radius, creature->GetExactDist(me) <= radius });
    }
    std::set<ObjectGuid> restingNear;
    // A point near a resting creature; \a walk skips the creatures the bot already stands near (every step of a walk
    // away from one starts inside its radius).
    auto nearResting = [&](float x, float y, float z, bool walk)
    {
        bool near = false;
        for (Resting const& r : resting)
            if ((!walk || !r.AroundMe) && r.C->GetExactDist(x, y, z) <= r.Radius)
            {
                restingNear.insert(r.C->GetGUID());
                near = true;
            }
        return near;
    };

    struct Candidate
    {
        float X, Y, Z;
        float Straight;
        float Walk;
        bool Current;
        char const* From;
        uint32 Soft = 0;
    };
    std::vector<Candidate> candidates;
    // A raid healer's second tier: the points that hold the anchor with the band off.
    std::vector<Candidate> relaxed;
    uint32 considered = 0;
    uint32 restingRejected = 0;
    uint32 crowdedRejected = 0;
    auto consider = [&](float x, float y, float z, char const* from)
    {
        ++considered;
        // Not on another member's exact point nor on the spot another member picked.
        bool const crowded = SpotCrowded(me, x, y, spread);
        if (crowded)
            ++crowdedRejected;
        bool const strict = !crowded && !misses(x, y, z, BOT_ENGAGE_RANGE_MARGIN);
        bool loose = false;
        if (raidHealer && !strict && !crowded)
        {
            bandOn = false;
            loose = !misses(x, y, z, BOT_ENGAGE_RANGE_MARGIN);
            bandOn = true;
        }
        if ((!strict && !loose) || picker.InTeleportTrigger(x, y, z))
            return;
        // A spot in a liquid that hurts the bot: the liquid step-out takes it back out at once.
        if (!me->IsImmuneToEnvironmentalDamage() && SpotInHarmfulLiquid(x, y, z))
            return;
        if (nearResting(x, y, z, false))
        {
            ++restingRejected;
            return;
        }
        Candidate c{ x, y, z, me->GetExactDist(x, y, z), -1.0f, false, from };
        if (raidHealer)
            c.Soft = softMisses(x, y, z, BOT_ENGAGE_RANGE_MARGIN, nullptr);
        (strict ? candidates : relaxed).push_back(c);
    };
    // Each ring's bearings are turned by a random phase drawn once per pick and each point lies a random
    // distance off the ring; a path point is moved by a random offset. Two members picking at once round one victim or
    // along one walk no longer take the same fixed point.
    auto ring = [&](Unit const* centre, float radius, char const* from)
    {
        float const phase = frand(0.0f, float(2.0 * M_PI) / float(BOT_HEALER_SPOT_BEARINGS));
        for (uint32 i = 0; i < BOT_HEALER_SPOT_BEARINGS; ++i)
        {
            float const angle = phase + float(i) * float(2.0 * M_PI) / float(BOT_HEALER_SPOT_BEARINGS);
            float x, y, z;
            if (picker.Ground(centre->GetPositionX(), centre->GetPositionY(), centre->GetPositionZ(),
                    radius + frand(-BOT_SPOT_RING_JITTER_YD, BOT_SPOT_RING_JITTER_YD), angle, x, y, z))
                consider(x, y, z, from);
        }
    };
    auto considerJittered = [&](G3D::Vector3 const& p, char const* from)
    {
        float x, y, z;
        if (picker.Ground(p.x, p.y, p.z, frand(0.0f, BOT_SPOT_PATH_JITTER_YD), frand(0.0f, float(2.0 * M_PI)), x, y, z)
            && std::fabs(z - p.z) <= 1.5f)
            consider(x, y, z, from);
        else
            consider(p.x, p.y, p.z, from);
    };
    // The points of the walk to \a to, every `BOT_STAND_PATH_STEP_YARDS`.
    // Returns whether the walk is complete (reaches \a to); an incomplete walk ends where the navmesh search stopped.
    auto pathPoints = [&](Unit const* to, std::vector<G3D::Vector3>& out)
    {
        out.clear();
        PathGenerator path(me);
        if (!path.CalculatePath(to->GetPositionX(), to->GetPositionY(), to->GetPositionZ(), false)
            || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)))
            return false;
        Movement::PointsArray const& points = path.GetPath();
        for (size_t i = 1; i < points.size(); ++i)
        {
            G3D::Vector3 const from = points[i - 1];
            G3D::Vector3 const to2 = points[i];
            uint32 const steps = std::max<uint32>(1, uint32(std::ceil((to2 - from).length() / BOT_STAND_PATH_STEP_YARDS)));
            for (uint32 step = 1; step <= steps; ++step)
                out.push_back(from + (to2 - from) * (float(step) / float(steps)));
        }
        return !(path.GetPathType() & PATHFIND_INCOMPLETE);
    };

    // Rings round the bot itself (the short walks), round the victim inside the spell's reach (a damage dealer) or
    // round the tank at `Bot.Heal.SpotDistance` (the healer), and the walk towards the unit it lost and the tank.
    Unit* const towardTank = tank ? static_cast<Unit*>(tank) : anchor ? static_cast<Unit*>(anchor)
        : healer ? static_cast<Unit*>(healer) : lostNow;
    std::vector<G3D::Vector3> walk;
    auto gather = [&]()
    {
        for (float radius : { 4.0f, 8.0f, 12.0f })
            ring(me, radius, "near");
        if (bossFight)
            for (float const fraction : { 0.3f, 0.7f })
                ring(target, bandMin + (bandMax - bandMin) * fraction, "boss_band");
        if (!healerPosture)
        {
            for (float radius = spellRange - BOT_ENGAGE_RANGE_MARGIN; radius >= 8.0f; radius -= 6.0f)
                ring(target, radius, "victim_ring");
        }
        else if (anchor)
        {
            float const spot = std::clamp(sConfigMgr->GetFloatDefault("Bot.Heal.SpotDistance", 15.0f), 5.0f, healRange - 3.0f);
            for (float radius : { spot, spot - 5.0f, spot + 5.0f })
                if (radius >= 5.0f && radius <= healRange - 3.0f)
                    ring(anchor, radius, "tank_ring");
        }
        if (lostNow)
        {
            pathPoints(lostNow, walk);
            for (G3D::Vector3 const& p : walk)
                considerJittered(p, "path_lost");
        }
        if (towardTank && towardTank != lostNow)
        {
            pathPoints(towardTank, walk);
            for (G3D::Vector3 const& p : walk)
                considerJittered(p, "path_tank");
        }
    };
    gather();

    // The shortest walk (whole yards: a strict weak ordering); its real path must not cross a resting creature's
    // aggro radius either.
    auto better = [](Candidate const& a, Candidate const& b)
    {
        if (a.Soft != b.Soft)
            return a.Soft < b.Soft;
        int32 const wa = int32(a.Walk >= 0.0f ? a.Walk : a.Straight);
        int32 const wb = int32(b.Walk >= 0.0f ? b.Walk : b.Straight);
        return wa < wb;
    };
    // A raid healer whose own stand holds the anchor only takes a spot that misses fewer counted members.
    if (raidHealer && currentRelaxedHolds)
    {
        auto notBetter = [&](Candidate const& c) { return c.Soft >= currentSoft; };
        candidates.erase(std::remove_if(candidates.begin(), candidates.end(), notBetter), candidates.end());
        relaxed.erase(std::remove_if(relaxed.begin(), relaxed.end(), notBetter), relaxed.end());
    }
    uint32 restingWalkRejected = 0;
    picker.StepBlocked = [&](float x, float y, float z)
    {
        if (!nearResting(x, y, z, true))
            return false;
        ++restingWalkRejected;
        return true;
    };
    // A spot leads back: the walk from it to the tank (or the anchor, the healer, the lost unit), to the target or to
    // the encounter's boss is complete. A spot on a navmesh island that the bot reaches but cannot leave fails this
    // test; the first pathed spot that passes (the sorted order) is the pick. The target and the boss count beside the
    // tank: a tank that chased an add up onto ground the navmesh does not join to the floor would fail every spot on
    // the floor.
    std::vector<Unit*> backRefs;
    for (Unit* const ref : { towardTank, target, noGoOn ? static_cast<Unit*>(noGo.Boss) : nullptr })
        if (ref && ref->IsInMap(me) && std::find(backRefs.begin(), backRefs.end(), ref) == backRefs.end())
            backRefs.push_back(ref);
    auto leadsBack = [&](float x, float y, float z)
    {
        if (backRefs.empty())
            return true;
        for (Unit* const ref : backRefs)
        {
            PathGenerator back(me);
            if (back.CalculatePath(x, y, z, ref->GetPositionX(), ref->GetPositionY(), ref->GetPositionZ(), false)
                && !(back.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_NOT_USING_PATH)))
                return true;
        }
        return false;
    };
    uint32 islandRejected = 0;
    uint32 tried = 0;
    Candidate pick{ 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, false, "" };
    bool picked = false;
    bool fallback = false;
    auto choose = [&](std::vector<Candidate>& list)
    {
        std::vector<Candidate> pathed;
        uint32 triedHere = 0;
        picker.Pick(list, pathed, better, BOT_HEALER_SPOT_PATHS, triedHere);
        tried += triedHere;
        for (Candidate const& c : pathed)
        {
            if (!leadsBack(c.X, c.Y, c.Z))
            {
                ++islandRejected;
                continue;
            }
            pick = c;
            picked = true;
            return;
        }
    };
    choose(candidates);
    // A raid healer with no spot in its band takes the best spot that holds the anchor nearer the boss.
    bool relaxedPick = false;
    if (!picked && raidHealer)
    {
        choose(relaxed);
        relaxedPick = picked;
    }
    // A damage dealer with no spot that holds both its victim and the party healer (a marked add across the room from
    // the healer) takes a spot that holds the victim alone, before any walk towards the tank.
    bool healerDropped = false;
    if (!picked && !healerPosture && needs.size() > 1)
    {
        needs.resize(1);
        healerDropped = true;
        candidates.clear();
        relaxed.clear();
        gather();
        choose(candidates);
    }
    picker.StepBlocked = nullptr;
    // A raid healer's walk towards the tank tests no band; one whose stand already holds the anchor stays.
    bandOn = !raidHealer;
    if (!picked && towardTank && !(raidHealer && currentRelaxedHolds))
    {
        // No point passes: the nearest point of the complete walk towards the tank that sees and reaches everything,
        // the resting creatures not tested; with none, the walk's end. An incomplete walk gives no pick.
        bool const complete = pathPoints(towardTank, walk);
        if (!complete)
            walk.clear();
        for (G3D::Vector3 const& p : walk)
            if (!misses(p.x, p.y, p.z, 0.0f) && !picker.InTeleportTrigger(p.x, p.y, p.z)
                && (me->IsImmuneToEnvironmentalDamage() || !SpotInHarmfulLiquid(p.x, p.y, p.z)))
            {
                pick = { p.x, p.y, p.z, me->GetExactDist(p.x, p.y, p.z), me->GetExactDist(p.x, p.y, p.z), false, "tank_line" };
                picked = true;
                break;
            }
        if (!picked && !walk.empty() && me->GetExactDist(walk.back().x, walk.back().y, walk.back().z) > 3.0f)
        {
            G3D::Vector3 const& p = walk.back();
            pick = { p.x, p.y, p.z, me->GetExactDist(p.x, p.y, p.z), me->GetExactDist(p.x, p.y, p.z), false, "tank_line_end" };
            picked = true;
        }
        fallback = picked;
    }
    // The bot itself on a navmesh island (a ledge a straight spline carried it onto): no walk from where it stands
    // reaches a point, nor leads to the tank, the target or the boss. It steps straight off the island, without a path,
    // to the nearest point that holds, leads back, lies no higher than the bot and is in its sight (over the island's
    // lip: the line is also tested a few yards higher, where only a wall blocks it). With no such point it walks to the
    // island's edge, the end of its path towards the tank, the target or the boss, and steps off from there.
    bool islandExit = false;
    bool const botIsland = !picked && !leadsBack(meX, meY, meZ);
    if (botIsland)
    {
        constexpr float IslandExitYd = 25.0f;
        constexpr uint32 IslandExitTries = 10;
        constexpr float IslandLipYd = 4.0f;
        std::vector<Candidate const*> nearest;
        for (Candidate const& c : candidates)
            if (c.Straight <= IslandExitYd && c.Z <= meZ + 1.0f)
                nearest.push_back(&c);
        std::sort(nearest.begin(), nearest.end(), [](Candidate const* a, Candidate const* b) { return a->Straight < b->Straight; });
        uint32 exitTries = 0;
        for (Candidate const* c : nearest)
        {
            if (exitTries >= IslandExitTries)
                break;
            float const eye = me->GetCollisionHeight();
            if (!me->GetMap()->isInLineOfSight(me->GetPhaseShift(), meX, meY, meZ + eye, c->X, c->Y, c->Z + eye,
                    LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2)
                && !me->GetMap()->isInLineOfSight(me->GetPhaseShift(), meX, meY, meZ + eye + IslandLipYd, c->X, c->Y,
                    c->Z + eye + IslandLipYd, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2))
                continue;
            ++exitTries;
            if (!leadsBack(c->X, c->Y, c->Z))
                continue;
            pick = *c;
            pick.From = "island_exit";
            picked = true;
            islandExit = true;
            break;
        }
        for (Unit* const ref : backRefs)
        {
            if (picked)
                break;
            PathGenerator edge(me);
            edge.CalculatePath(ref->GetPositionX(), ref->GetPositionY(), ref->GetPositionZ(), false);
            Movement::PointsArray const& points = edge.GetPath();
            if (!(edge.GetPathType() & PATHFIND_INCOMPLETE) || points.empty())
                continue;
            G3D::Vector3 const& end = points.back();
            float const endYd = me->GetExactDist(end.x, end.y, end.z);
            if (endYd <= 3.0f)
                continue;
            pick = { end.x, end.y, end.z, endYd, edge.GetPathLength(), false, "island_edge" };
            picked = true;
        }
    }

    char const* const what = healerPosture ? (picked ? "healer_spot" : "healer_spot_none") : (picked ? "dps_spot" : "dps_spot_none");
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", what).Str("posture", healerPosture ? "healer" : "ranged")
        .Str("rule", "stand").Str("reason", reason).Str("lost", lostName).Bool("boss", bossFight).Real("band_min", bandMin)
        .Real("spread", spread)
        .Str("lost_unit", lostNow ? lostNow->GetName() : std::string("none"))
        .Str("victim", target->GetName()).Real("victim_yd", picked ? target->GetExactDist(pick.X, pick.Y, pick.Z) : me->GetExactDist(target))
        .Real("victim_x", target->GetPositionX()).Real("victim_y", target->GetPositionY())
        .Real("victim_z", target->GetPositionZ()).Real("victim_height", target->GetCollisionHeight())
        .Real("spell_range", needs.empty() ? 0.0f : needs.front().Range)
        .Str("healer", healer ? healer->GetName() : std::string("none"))
        .Str("tank", tank ? tank->GetName() : std::string("none"))
        .Real("tank_yd", picked && tank ? tank->GetExactDist(pick.X, pick.Y, pick.Z) : 0.0f)
        .UInt("needs", uint32(needs.size())).Bool("healer_dropped", healerDropped).Bool("bot_island", botIsland).Str("from", pick.From).UInt("fallback", fallback ? 1 : 0).UInt("kept", 0)
        .UInt("soft_needs", uint32(softNeeds.size())).UInt("soft_missed", picked ? pick.Soft : currentSoft)
        .UInt("current_soft_missed", currentSoft).UInt("relaxed", uint32(relaxed.size())).UInt("relaxed_pick", relaxedPick ? 1 : 0)
        .Real("walk_yd", picked ? (pick.Walk >= 0.0f ? pick.Walk : pick.Straight) : 0.0f)
        .UInt("candidates", considered).UInt("passed", uint32(candidates.size())).UInt("pathed", tried).UInt("island_rejected", islandRejected)
        .UInt("resting_rejected", restingRejected).UInt("resting_walk_rejected", restingWalkRejected).UInt("crowded", crowdedRejected)
        .UInt("resting", uint32(restingNear.size())).UInt("resting_around", uint32(resting.size()))
        .Real("x", picked ? pick.X : me->GetPositionX()).Real("y", picked ? pick.Y : me->GetPositionY())
        .Real("z", picked ? pick.Z : me->GetPositionZ()).Emit();

    if (!picked)
    {
        _stand.NextPickMs = now + BOT_STAND_NONE_RETRY_MS;
        // A walking add no spot reaches (it walks on ground the navmesh does not join to the bot's) is given back: the
        // dealer leaves it for `BOT_STAND_GIVEN_BACK_MS` and takes the next add or the boss (`EncounterSpreadPick`).
        if (!healerPosture && BotEncounter::IsWalkingSpreadAdd(target))
        {
            for (auto itr = _standGivenBack.begin(); itr != _standGivenBack.end();)
                itr = getMSTimeDiff(itr->second, now) >= BOT_STAND_GIVEN_BACK_MS ? _standGivenBack.erase(itr) : std::next(itr);
            _standGivenBack[target->GetGUID()] = now ? now : 1;
            BotEvent("Combat", "target", "stand_given_back").Bot(me).Str("unit", target->GetName()).UInt("entry", target->GetEntry())
                .Str("reason", reason).Real("distance", me->GetExactDist(target)).Real("dz", me->GetPositionZ() - target->GetPositionZ())
                .Emit();
            if (_assistTarget == target->GetGUID())
                StopPartyAssist("no stand reaches the walking add: it is given back to the dealers that reach it");
            me->AttackStop();
        }
        return true;
    }
    // The stand (the fallback walks above test no resting creature) keeps out of un-engaged aggro radii;
    // a refused one is not walked to and the bot stands.
    if (!sBotDungeonMgr->MemberMoveAllowed(me, pick.X, pick.Y, pick.Z, healerPosture ? "healer_spot" : "ranged_spot"))
    {
        _stand.NextPickMs = now + BOT_STAND_NONE_RETRY_MS;
        return true;
    }
    _stand.NextPickMs = now + BOT_HEALER_SPOT_REPICK_MS;
    _stand.MissSinceMs = 0;
    ClaimSpot(pick.X, pick.Y);
    if (!MayMove(MoveOwner::Stand, "stand_pick"))
        return true;
    // The hazard rule's cast cut (cancel unless 500 ms or less is left) for a boss encounter's band walk.
    if (bossMiss && me->IsMovementPreventedByCasting())
        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = me->GetCurrentSpell(slot);
            if (!spell || me->CanCastSpellWhileMoving(spell->GetSpellInfo()) || spell->GetTimer() <= 500)
                continue;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cancel_cast").UInt("spell", spell->GetSpellInfo()->Id)
                .UInt("left_ms", uint32(std::max(spell->GetTimer(), 0))).Str("source", "boss_band").Emit();
            me->InterruptSpell(slot, slot == CURRENT_CHANNELED_SPELL);
        }
    if (islandExit)
        motion->MovePoint(0, pick.X, pick.Y, pick.Z, false);
    else
    {
        float dx = pick.X, dy = pick.Y, dz = pick.Z;
        StandWalkDest(me, dx, dy, dz);
        motion->MovePoint(0, dx, dy, dz);
    }
    _stand.Move = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    _stand.MoveStartMs = now;
    _stand.MoveX = pick.X;
    _stand.MoveY = pick.Y;
    _stand.MoveZ = pick.Z;
    _stand.Legs = 0;
    _stand.ForVictim = !healerPosture && lostNow == target;
    _stand.IslandExit = islandExit;
    _stand.Launched = !me->movespline->Finalized();
    return true;
}

bool BotAI::IsStandWalking() const
{
    if (!_stand.Move || !_stand.ForVictim)
        return false;
    // The walk's point move is the active one: its spline is launched at the motion master's next update, so a cast
    // started in the tick the walk was installed would stop it before its first step.
    MotionMaster const* const motion = me->GetMotionMaster();
    return static_cast<void const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE)) == _stand.Move
        && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
}

namespace
{
    /// Whether the walkable surface at (x, y) lies more than `stepYd` above or below `target`'s feet. The floor is searched
    /// from 9 yd over the target: a search from just over its feet finds the floor under a slope or a ledge beside it and
    /// misses the slope itself, which a chase to that side then climbs.
    bool SpotOffTargetFloor(Player* bot, Unit const* target, float x, float y, float stepYd)
    {
        constexpr float SpotFloorProbeYd = 9.0f;
        float surface = target->GetPositionZ() + SpotFloorProbeYd;
        bot->UpdateAllowedPositionZ(x, y, surface);
        return std::fabs(surface - target->GetPositionZ()) > stepYd;
    }
}

namespace
{
    /// How far (yd, horizontal) the knockback a creature casts around itself throws a unit standing at its melee reach:
    /// the largest of its SmartAI casts' and creature spells' knock-back effects that hit an area around the caster
    /// (`Spell::EffectKnockBack`: speed xy = misc value / 10, speed z = the effect value / 10, a ballistic flight). 0
    /// for a creature with none. Read once per creature entry.
    float RadialKnockYd(Creature const* creature)
    {
        static std::mutex lock;
        static std::unordered_map<uint32, float> byEntry;
        uint32 const entry = creature->GetEntry();
        {
            std::lock_guard<std::mutex> guard(lock);
            if (auto const found = byEntry.find(entry); found != byEntry.end())
                return found->second;
        }
        std::set<uint32> spells;
        for (uint32 const spell : creature->m_spells)
            if (spell)
                spells.insert(spell);
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
            if (holder.action.type == SMART_ACTION_CAST && holder.action.cast.spell)
                spells.insert(holder.action.cast.spell);
        float knockYd = 0.0f;
        for (uint32 const spell : spells)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE))
                for (SpellEffectInfo const& effect : info->GetEffects())
                {
                    if (!effect.IsEffect(SPELL_EFFECT_KNOCK_BACK) && !effect.IsEffect(SPELL_EFFECT_KNOCK_BACK_DEST))
                        continue;
                    Targets const a = effect.TargetA.GetTarget();
                    if (!effect.IsTargetingArea() || (a != TARGET_DEST_CASTER && a != TARGET_SRC_CASTER && a != TARGET_UNIT_CASTER))
                        continue;
                    float const speedXY = std::fabs(float(effect.MiscValue) * 0.1f);
                    float const speedZ = std::max(0.0f, float(effect.CalcValue()) * 0.1f);
                    knockYd = std::max(knockYd, std::min(60.0f, speedXY * 2.0f * speedZ / Movement::gravity));
                }
        std::lock_guard<std::mutex> guard(lock);
        byEntry[entry] = knockYd;
        return knockYd;
    }
}

void BotAI::PickMeleeDpsAngle(Unit* target, float& angle, float& tolerance)
{
    angle = float(M_PI);
    tolerance = BOT_MELEE_BEHIND_TOLERANCE;

    Player* healer = nullptr;
    Player* tank = nullptr;
    Position healerAt;
    float healerEye = 0.0f;
    if (!ResolveDpsSight(target, healer, tank, healerAt, healerEye))
    {
        _dpsSpot = DpsSpot();
        return;
    }
    // A new victim starts behind it with no pick; the place is kept while the victim,
    // the healer or the tank moves.
    if (!_dpsSpot.Has || _dpsSpot.Victim != target->GetGUID())
    {
        _dpsSpot = DpsSpot();
        _dpsSpot.Has = true;
        _dpsSpot.Victim = target->GetGUID();
    }

    // It re-picks only when, at melee reach, it has lost sight of its victim or of the healer (the tank, for
    // a melee healer) for `BOT_STAND_MISS_GRACE_MS`; the chase itself keeps the reach.
    uint32 const now = getMSTime();
    bool const casting = _faceHold.Active || me->HasUnitState(UNIT_STATE_CASTING) || me->IsNonMeleeSpellCast(false);
    char const* reason = nullptr;
    char const* lost = "";
    if (!casting && now >= _dpsSpot.NextMs && me->IsWithinMeleeRange(target))
    {
        float const ez = BotSteer::EyeZ(me->GetMap(), me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(),
            me->GetCollisionHeight());
        if (!BotEyesMeet(me->GetMap(), me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(), ez, target))
            lost = "victim";
        else if (!BotEyesMeetAt(me->GetMap(), me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(), ez,
                     healerAt.GetPositionX(), healerAt.GetPositionY(),
                     BotSteer::EyeZ(me->GetMap(), me->GetPhaseShift(), healerAt.GetPositionX(), healerAt.GetPositionY(),
                         healerAt.GetPositionZ(), healerEye)))
            lost = IsMeleeHealer(me) ? "tank" : "healer";
        if (!*lost)
            _dpsSpot.MissSinceMs = 0;
        else if (!_dpsSpot.MissSinceMs)
            _dpsSpot.MissSinceMs = now;
        else if (getMSTimeDiff(_dpsSpot.MissSinceMs, now) >= BOT_STAND_MISS_GRACE_MS)
            reason = "lost_sight";
    }
    // A bot standing at its spot in a liquid that hurts it (the spot behind a boss that wades at a pool's rim) picks
    // again: the spots in such a liquid are left out below.
    BotHazard::LiquidContact liquidHere;
    if (!reason && now >= _dpsSpot.NextMs && !me->IsImmuneToEnvironmentalDamage() && BotHazard::InHarmfulLiquid(me, liquidHere))
    {
        reason = "in_liquid";
        _dpsSpot.NextMs = now + 1000;
    }
    // A victim that knocks back every unit around itself is judged once per victim before the first knock: the spot is
    // one whose throw lands on the victim's floor and walks back.
    Creature const* const victimCreature = target->ToCreature();
    float const knockYd = victimCreature ? RadialKnockYd(victimCreature) : 0.0f;
    if (!reason && knockYd > 0.0f && !_dpsSpot.KnockJudged)
        reason = "knock_landing";
    if (!reason)
    {
        // The held pick, or behind until one is made for this victim.
        angle = _dpsSpot.Angle;
        tolerance = _dpsSpot.Tolerance;
        return;
    }
    _dpsSpot.MissSinceMs = 0;

    BotSpotPicker picker(me);
    NoteDpsSpotContext(target, tank, healerAt);

    // The spots at melee reach around the victim, relative to its facing, in the order they are preferred.
    float const reach = std::max(0.5f, target->GetCombatReach() + me->GetCombatReach() * 0.5f);
    struct Spot
    {
        float Angle, Tolerance;
    };
    // The front diagonals are tried only against a victim's knockback, after every spot behind and beside it.
    Spot const spots[] = {
        { float(M_PI), BOT_MELEE_BEHIND_TOLERANCE },
        { float(M_PI) * 0.75f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.25f, BOT_DPS_MELEE_SIDE_TOLERANCE },
        { float(M_PI) * 0.5f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.5f, BOT_DPS_MELEE_SIDE_TOLERANCE },
        { float(M_PI) * 0.25f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.75f, BOT_DPS_MELEE_SIDE_TOLERANCE },
    };
    constexpr int32 SpotsBehindAndBeside = 5;
    _dpsSpot.KnockJudged = true;
    // Where the victim's knockback throws a unit standing at (x, y, z): away from the victim by `knockYd`. The throw is
    // kept when it lands within KnockLandStepYd of the victim's floor, out of a harmful liquid, and the landing walks back
    // to the spot (one navmesh island, a path no longer than three throws).
    constexpr float KnockLandStepYd = 4.0f;
    uint32 knockRefused = 0;
    auto knockLands = [&](float x, float y, float z)
    {
        float const dx = x - target->GetPositionX(), dy = y - target->GetPositionY();
        float const len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.1f)
            return false;
        float const lx = x + dx / len * knockYd, ly = y + dy / len * knockYd;
        if (SpotOffTargetFloor(me, target, lx, ly, KnockLandStepYd))
            return false;
        float lz = target->GetPositionZ() + 9.0f;
        me->UpdateAllowedPositionZ(lx, ly, lz);
        if (!me->IsImmuneToEnvironmentalDamage())
            if (BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(me, lx, ly, lz); liquid.Contact && liquid.Harmful)
                return false;
        PathGenerator back(me);
        back.CalculatePath(lx, ly, lz, x, y, z, false);
        return back.GetPathType() == PATHFIND_NORMAL && back.GetPathLength() <= knockYd * 3.0f;
    };
    float const healRange = sBotRotationMgr->HealRange(me);

    // A melee healer's spot also has to see the rest of the party it heals (every living member on
    // its map other than itself and the tank, within heal range of the spot).
    bool const meleeHealer = IsMeleeHealer(me);
    std::vector<Player*> party;
    if (meleeHealer)
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* member = reference.GetSource())
                    if (member != me && member != tank && member->IsAlive() && member->IsInMap(me))
                        party.push_back(member);
    auto partySeen = [&](float x, float y, float z)
    {
        uint32 n = 0;
        for (Player* member : party)
            if (member->GetExactDist(x, y, z) <= healRange && picker.Sees(member, x, y, z))
                ++n;
        return n;
    };

    int32 healerPick = -1, tankPick = -1;
    float px = 0.0f, py = 0.0f, pz = 0.0f, tx = 0.0f, ty = 0.0f, tz = 0.0f;
    uint32 considered = 0;
    // A spot up the slope or ledge beside the victim is taken only when no spot round it is on its floor (the first pass
    // leaves it out).
    constexpr float DpsSpotFloorStepYd = 1.5f;
    // Against a knockback the passes that judge the throw come first; the last two take any spot (the throw is then
    // the follow layer's to recover from).
    uint32 const firstPass = knockYd > 0.0f ? 0 : 2;
    bool knockKept = false;
    for (uint32 pass = firstPass; pass < 4 && healerPick < 0 && tankPick < 0; ++pass)
        for (int32 i = 0; i < (pass < 2 ? int32(std::size(spots)) : SpotsBehindAndBeside) && healerPick < 0; ++i)
        {
            bool const judgeKnock = pass < 2;
            float x, y, z;
            float const bearing = Position::NormalizeOrientation(target->GetOrientation() + spots[i].Angle);
            // On the victim's floor, or on a floor above it within melee reach (`BotSpotPicker::MeleeGround`).
            if (!picker.MeleeGround(target, reach, bearing, x, y, z) || !picker.Sees(target, x, y, z) || picker.InTeleportTrigger(x, y, z)
                || (pass % 2 == 0 && SpotOffTargetFloor(me, target, x, y, DpsSpotFloorStepYd)))
                continue;
            if (!me->IsImmuneToEnvironmentalDamage())
                if (BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(me, x, y, z); liquid.Contact && liquid.Harmful)
                    continue;
            if (judgeKnock && !knockLands(x, y, z))
            {
                ++knockRefused;
                continue;
            }
            knockKept = judgeKnock;
            ++considered;
            if (healerAt.GetExactDist(x, y, z) <= healRange && picker.SeesPoint(healerAt, healerEye, x, y, z)
                && (!meleeHealer || partySeen(x, y, z) == party.size()))
            {
                healerPick = i;
                px = x, py = y, pz = z;
            }
            else if (tankPick < 0 && tank && picker.Sees(tank, x, y, z))
            {
                tankPick = i;
                tx = x, ty = y, tz = z;
            }
        }

    int32 const pick = healerPick >= 0 ? healerPick : tankPick;
    _dpsSpot.HealerSeen = healerPick >= 0;
    // No angle sees the healer on this geometry - not re-run every second.
    if (healerPick < 0)
        _dpsSpot.NextMs = now + BOT_MELEE_SPOT_NONE_RETRY_MS;
    if (meleeHealer)
    {
        // The melee healer's own posture rows. `HealerSeen` here means the spot sees the tank and the whole
        // party (the `lost_sight` re-pick then watches the tank, `healerAt`).
        if (pick < 0)
        {
            _dpsSpot.Valid = false;
            _dpsSpot.Angle = float(M_PI);
            _dpsSpot.Tolerance = BOT_MELEE_BEHIND_TOLERANCE;
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "healer_spot_none").Str("posture", "melee").Str("lost", lost)
                .Str("reason", reason).Str("victim", target->GetName()).Str("anchor", healer->GetName()).Str("anchor_role", "tank")
                .UInt("candidates", considered).UInt("members", uint32(party.size())).Emit();
            return;
        }
        float const x = healerPick >= 0 ? px : tx, y = healerPick >= 0 ? py : ty, z = healerPick >= 0 ? pz : tz;
        _dpsSpot.Valid = true;
        _dpsSpot.Angle = spots[pick].Angle;
        _dpsSpot.Tolerance = spots[pick].Tolerance;
        _dpsSpot.Spot.Relocate(x, y, z);
        angle = _dpsSpot.Angle;
        tolerance = _dpsSpot.Tolerance;
        Unit* const victimOf = target->GetVictim();
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "healer_spot").Str("posture", "melee").Str("reason", reason).Str("lost", lost)
            .Str("anchor", healer->GetName()).Str("anchor_role", "tank").Real("tank_yd", healer->GetExactDist(x, y, z))
            .UInt("tank_los", picker.Sees(healer, x, y, z) ? 1 : 0)
            .UInt("members_los", partySeen(x, y, z)).UInt("members", uint32(party.size()))
            .Str("victim", target->GetName()).Str("victim_of", victimOf ? victimOf->GetName() : std::string("none"))
            .UInt("on_tank_victim", healer->GetVictim() == target ? 1 : 0).Real("victim_yd", target->GetExactDist(x, y, z))
            .Real("angle_deg", spots[pick].Angle * (180.0f / float(M_PI))).UInt("frontal", 0)
            .UInt("kept", ChaseAngle(spots[pick].Angle, spots[pick].Tolerance).IsAngleOkay(target->GetRelativeAngle(me)) ? 1 : 0)
            .Real("walk_yd", me->GetExactDist(x, y, z)).UInt("candidates", considered)
            .Real("x", x).Real("y", y).Real("z", z).Emit();
        return;
    }
    if (pick < 0)
    {
        _dpsSpot.Valid = false;
        _dpsSpot.Angle = float(M_PI);
        _dpsSpot.Tolerance = BOT_MELEE_BEHIND_TOLERANCE;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "dps_spot_none").Str("posture", "melee").Str("lost", lost)
            .Str("reason", reason).Str("victim", target->GetName()).Str("healer", healer->GetName())
            .Real("victim_x", target->GetPositionX()).Real("victim_y", target->GetPositionY())
            .Real("victim_z", target->GetPositionZ()).Real("victim_height", target->GetCollisionHeight())
            .Str("tank", tank ? tank->GetName() : std::string("none")).UInt("candidates", considered).Emit();
        return;
    }

    _dpsSpot.Valid = true;
    _dpsSpot.Angle = spots[pick].Angle;
    _dpsSpot.Tolerance = spots[pick].Tolerance;
    float const x = healerPick >= 0 ? px : tx, y = healerPick >= 0 ? py : ty, z = healerPick >= 0 ? pz : tz;
    _dpsSpot.Spot.Relocate(x, y, z);
    angle = _dpsSpot.Angle;
    tolerance = _dpsSpot.Tolerance;
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "dps_spot").Str("posture", "melee").Str("reason", reason).Str("lost", lost)
        .Str("victim", target->GetName()).UInt("victim_los", 1).Real("victim_yd", target->GetExactDist(x, y, z))
        .Str("healer", healer->GetName()).UInt("healer_los", healerPick >= 0 ? 1 : 0)
        .Real("healer_yd", healerAt.GetExactDist(x, y, z))
        .Str("tank", tank ? tank->GetName() : std::string("none")).UInt("tank_los", tank && picker.Sees(tank, x, y, z) ? 1 : 0)
        .Real("angle_deg", spots[pick].Angle * (180.0f / float(M_PI))).UInt("kept", ChaseAngle(spots[pick].Angle, spots[pick].Tolerance)
            .IsAngleOkay(target->GetRelativeAngle(me)) ? 1 : 0).Real("walk_yd", me->GetExactDist(x, y, z))
        .UInt("candidates", considered).Real("x", x).Real("y", y).Real("z", z)
        .Real("knock_yd", knockYd).UInt("knock_refused", knockRefused).Bool("knock_kept", knockKept).Emit();
}

namespace
{
    /// In the melee gate's own mode the spot is re-picked when the target stands this far from where it stood
    /// at the pick, at most this often (a held spot is re-tested every `BOT_FOLLOW_GATE_TEST_MS`).
    constexpr float BOT_MELEE_GATE_REPICK_YD = 1.5f;
    constexpr uint32 BOT_MELEE_GATE_REPICK_MS = 250;
    /// A member with no allowed spot at melee reach that stands inside a radius steps out up to this far, at
    /// most this many points tested.
    constexpr float BOT_MELEE_GATE_STEP_MAX_YD = 10.0f;
    constexpr uint32 BOT_MELEE_GATE_STEP_MAX_TESTS = 20;
    /// A member standing still this long short of its spot (more than BOT_MELEE_GATE_SHORT_YD from it, or out
    /// of melee reach of the target) gives the spot up and picks again, never within BOT_MELEE_GATE_FAILED_YD of it.
    constexpr uint32 BOT_MELEE_GATE_SHORT_MS = 2000;
    constexpr float BOT_MELEE_GATE_SHORT_YD = 1.0f;
    constexpr float BOT_MELEE_GATE_FAILED_YD = 1.5f;

    /// A ledge drop on a walk: two consecutive points where z falls more than BOT_LEDGE_DROP_Z_YD over less than
    /// BOT_LEDGE_DROP_RUN_YD horizontally to a point more than BOT_LEDGE_DROP_Z_YD under \a refZ (the floor the walk is for:
    /// the target's, the spot's, the anchor's) - a ground search under a floor polygon's edge that found the floor below
    /// (NormalizePath keeps a ground z less than PathGenerator::SURFACE_MISS_DROP_YD under the navmesh z). A steep stair
    /// down to the target's own floor is no drop. A walk's end more
    /// than BOT_LEDGE_DROP_Z_YD under the target and under the walk's start, from which the navmesh has no complete path
    /// back to the start, is one too.
    constexpr float BOT_LEDGE_DROP_Z_YD = 1.5f;
    constexpr float BOT_LEDGE_DROP_RUN_YD = 1.5f;

    template<class Points>
    bool PointsLedgeDrop(Points const& pts, float refZ, float& atX, float& atY, float& atZ, float& dz)
    {
        for (size_t i = 1; i < pts.size(); ++i)
        {
            float const fall = pts[i - 1].z - pts[i].z;
            if (fall > BOT_LEDGE_DROP_Z_YD && pts[i].z < refZ - BOT_LEDGE_DROP_Z_YD
                && std::hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y) < BOT_LEDGE_DROP_RUN_YD)
            {
                atX = pts[i].x;
                atY = pts[i].y;
                atZ = pts[i].z;
                dz = -fall;
                return true;
            }
        }
        return false;
    }

    /// The end of a walk from \a start to \a end lies under the target's floor with no way back (see above).
    bool EndBelowCut(Player* bot, G3D::Vector3 const& start, G3D::Vector3 const& end, float targetZ, uint32& pathType)
    {
        pathType = 0;
        if (end.z >= targetZ - BOT_LEDGE_DROP_Z_YD || end.z >= start.z - BOT_LEDGE_DROP_Z_YD)
            return false;
        PathGenerator back(bot);
        back.CalculatePath(end.x, end.y, end.z, start.x, start.y, start.z, false);
        pathType = uint32(back.GetPathType());
        return !(back.GetPathType() & PATHFIND_NORMAL) || (back.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE));
    }

    /// The bot walks to (x, y, z) on the navmesh: a complete path that ends on the point (a spot on another
    /// floor, under a ledge or across a gap the mesh does not join is no spot to walk to).
    bool MeleeGateReaches(Player* bot, float x, float y, float z)
    {
        if (bot->GetExactDist(x, y, z) <= 0.5f)
            return true;
        PathGenerator path(bot);
        if (!path.CalculatePath(x, y, z, false) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)))
            return false;
        G3D::Vector3 const end = path.GetPath().empty() ? path.GetActualEndPosition() : path.GetPath().back();
        if (std::hypot(end.x - x, end.y - y) > 1.0f || std::fabs(end.z - z) > 2.0f)
            return false;
        // A walk that steps off a ledge (Shadowfang Keep's hall floor into the pocket under it) is no walk.
        float dx, dy, dz, ddz;
        return !PointsLedgeDrop(path.GetPath(), z, dx, dy, dz, ddz);
    }
}

bool BotAI::MeleeGateHolds(Unit* target, float wantRel)
{
    if (!me->GetMap()->IsDungeon() || !sBotDungeonMgr->InRunOnMap(me))
    {
        _meleeGateOwn = _meleeGateHeld = _meleeGateSpotSet = false;
        _meleeGateTarget.Clear();
        return false;
    }

    uint32 const now = getMSTime();
    if (target->GetGUID() != _meleeGateTarget)
    {
        _meleeGateTarget = target->GetGUID();
        _meleeGateNextMs = 0;
        _meleeGateOwn = _meleeGateHeld = _meleeGateSpotSet = _meleeGateFailedSet = false;
        _meleeGateSplineId = 0;
        _meleeGateShortSinceMs = 0;
    }

    MotionMaster* const motion = me->GetMotionMaster();
    Creature* nearest = nullptr;
    float margin = 0.0f;

    if (!_meleeGateOwn)
    {
        // The chase's own move. Its stand point turns with the target's facing (`ChaseAngle` is relative to
        // it) and a plain chase ends where its shortened path does, so the end of every spline it runs (a re-path when the
        // target moved or turned, a facing relaunch) is tested, not only the sampled point below.
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE && me->movespline->Initialized()
            && !me->movespline->Finalized() && me->movespline->GetId() != _meleeGateSplineId)
        {
            _meleeGateSplineId = me->movespline->GetId();
            G3D::Vector3 const end = me->movespline->FinalDestination();
            if (!sBotDungeonMgr->MemberSpotClear(me, end.x, end.y, end.z, nearest, margin))
            {
                _meleeGateOwn = true;
                MeleeGatePick(target, wantRel, "chase_end", nearest, margin, end.x, end.y, end.z);
                return true;
            }
            // The walk to the end is tested too, against the encounter bosses not yet engaged: a chase that leads round
            // a pit or a ledge to a target below it can pass inside a boss's aggro radius on the way and pull it.
            float px = 0.0f, py = 0.0f, pz = 0.0f;
            if (Creature* const boss = sBotDungeonMgr->PathEntersUnengagedBoss(me, me->movespline->GetPathPoints(), px, py, pz, margin, target))
            {
                _meleeGateOwn = true;
                MeleeGatePick(target, wantRel, "chase_path", boss, margin, px, py, pz);
                return true;
            }
            // A chase spline that steps off a ledge under the target's floor (Shadowfang Keep: the path along
            // the hall floor polygon's edge, its ground search at the floor's collision hole 2 yd lower) is refused too.
            auto const& pts = me->movespline->GetPathPoints();
            float dropX = end.x, dropY = end.y, dropZ = end.z, dz = 0.0f;
            uint32 backType = 0;
            char const* rule = nullptr;
            if (PointsLedgeDrop(pts, target->GetPositionZ(), dropX, dropY, dropZ, dz))
                rule = "step";
            else if (!pts.empty() && EndBelowCut(me, pts.front(), end, target->GetPositionZ(), backType))
            {
                rule = "end_below";
                dz = end.z - pts.front().z;
            }
            if (rule)
            {
                _meleeGateOwn = true;
                _meleeGateDropRule = rule;
                _meleeGateDropDz = dz;
                _meleeGateDropBackType = backType;
                _meleeGateDropPoints = uint32(pts.size());
                MeleeGatePick(target, wantRel, "ledge_drop", nullptr, 0.0f, dropX, dropY, dropZ);
                return true;
            }
        }

        if (now < _meleeGateNextMs)
            return false;
        _meleeGateNextMs = now + BOT_FOLLOW_GATE_TEST_MS;

        // The chase's stand: melee reach from the target on the wanted angle (relative to the target's facing, as
        // `ChaseAngle` is); a plain chase comes in on the bot's own side.
        float const reach = std::max(0.5f, target->GetCombatReach() + me->GetCombatReach() * 0.5f);
        float const a = target->GetOrientation() + wantRel;
        float const x = target->GetPositionX() + std::cos(a) * reach;
        float const y = target->GetPositionY() + std::sin(a) * reach;
        float const z = target->GetPositionZ();
        if (!sBotDungeonMgr->MemberMoveAllowed(me, x, y, z, "melee_chase"))
        {
            sBotDungeonMgr->MemberSpotClear(me, x, y, z, nearest, margin);
            _meleeGateOwn = true;
            MeleeGatePick(target, wantRel, "wanted", nearest, margin, x, y, z);
            return true;
        }
        // The spot the bot stands on (or passes), whatever move took it there.
        if (!sBotDungeonMgr->MemberSpotClear(me, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), nearest, margin))
        {
            _meleeGateOwn = true;
            MeleeGatePick(target, wantRel, "own_spot", nearest, margin, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
            return true;
        }
        return false;
    }

    // The gate's own mode: the bot walks to or stands on the spot it picked (fixed in world space), or stands out.
    // A walk to the spot that passes inside an un-engaged encounter boss's aggro radius is stopped: the member stands
    // out where it is and looks for a spot again on the gate's test clock.
    if (me->movespline->Initialized() && !me->movespline->Finalized() && me->movespline->GetId() != _meleeGateSplineId)
    {
        _meleeGateSplineId = me->movespline->GetId();
        float px = 0.0f, py = 0.0f, pz = 0.0f;
        if (Creature* const boss = sBotDungeonMgr->PathEntersUnengagedBoss(me, me->movespline->GetPathPoints(), px, py, pz, margin, target))
        {
            motion->MoveIdle();
            me->StopMoving();
            _meleeGateSpotSet = false;
            _meleeGateHeld = true;
            _meleeGateNextMs = now + BOT_FOLLOW_GATE_TEST_MS;
            BotEvent("Group", "pull", "melee_gate").Bot(me).Str("why", "walk_path").Str("result", "stand")
                .Str("target", target->GetName()).UInt("entry", target->GetEntry())
                .Str("nearest_name", boss->GetName()).UInt("nearest_entry", boss->GetEntry()).Real("margin_yd", margin)
                .Real("x", px).Real("y", py).Real("z", pz).Emit();
            FaceForAction(me, target);
            return true;
        }
    }
    bool repick = false;
    char const* why = "";
    float testX = me->GetPositionX(), testY = me->GetPositionY(), testZ = me->GetPositionZ();
    if (now >= _meleeGateNextMs)
    {
        _meleeGateNextMs = now + BOT_FOLLOW_GATE_TEST_MS;
        if (_meleeGateSpotSet)
            _meleeGateSpot.GetPosition(testX, testY, testZ);
        if (!sBotDungeonMgr->MemberSpotClear(me, testX, testY, testZ, nearest, margin))
        {
            repick = true;
            why = _meleeGateSpotSet ? "spot" : "own_spot";
        }
        else if (_meleeGateHeld)
            repick = true;   // a member standing out looks for a melee spot again
    }
    if (!repick && _meleeGateSpotSet && !_meleeGateHeld && getMSTimeDiff(_meleeGatePickMs, now) >= BOT_MELEE_GATE_REPICK_MS
        && target->GetExactDist(_meleeGateTargetAt) > BOT_MELEE_GATE_REPICK_YD)
        repick = true;
    // A walk that ended short of the spot (or a spot the target no longer stands in reach of): given up and re-picked.
    bool const standing = !me->movespline->Initialized() || me->movespline->Finalized();
    if (!repick && _meleeGateSpotSet && !_meleeGateHeld && standing
        && (me->GetExactDist(_meleeGateSpot) > BOT_MELEE_GATE_SHORT_YD || !me->IsWithinMeleeRange(target)))
    {
        if (!_meleeGateShortSinceMs)
            _meleeGateShortSinceMs = now ? now : 1;
        else if (getMSTimeDiff(_meleeGateShortSinceMs, now) >= BOT_MELEE_GATE_SHORT_MS)
        {
            repick = true;
            why = "unreached";
            _meleeGateFailedSet = true;
            _meleeGateFailed = _meleeGateSpot;
            _meleeGateSpot.GetPosition(testX, testY, testZ);
        }
    }
    else
        _meleeGateShortSinceMs = 0;
    if (repick)
    {
        _meleeGateShortSinceMs = 0;
        MeleeGatePick(target, wantRel, why, nearest, margin, testX, testY, testZ);
        return true;
    }

    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        // Another layer installed a chase: the spot's walk replaces it.
        if (_meleeGateSpotSet && me->GetExactDist(_meleeGateSpot) > 0.5f)
            {
                float gx = _meleeGateSpot.GetPositionX(), gy = _meleeGateSpot.GetPositionY(), gz = _meleeGateSpot.GetPositionZ();
                BotEncounter::DetourFor(me, gx, gy, gz);
                if (MayMove(MoveOwner::Stand, "melee_gate"))
                    motion->MovePoint(0, gx, gy, gz);
            }
        else
        {
            motion->MoveIdle();
            me->StopMoving();
        }
    }
    _meleeChaseGenerator = nullptr;
    if (active != POINT_MOTION_TYPE || me->movespline->Finalized())
        FaceForAction(me, target);
    return true;
}

void BotAI::MeleeGatePick(Unit* target, float wantRel, char const* why, Creature* nearest, float margin, float testX, float testY,
    float testZ)
{
    uint32 const now = getMSTime();
    _meleeGatePickMs = now;
    _meleeGateTargetAt = target->GetPosition();
    bool const wasHeld = _meleeGateHeld;

    // The spots at melee reach round the target, the wanted angle first, then the nearest ones either side of it.
    BotSpotPicker picker(me);
    float const reach = std::max(0.5f, target->GetCombatReach() + me->GetCombatReach() * 0.5f);
    bool found = false;
    float px = 0.0f, py = 0.0f, pz = 0.0f, pickMargin = 0.0f, offDeg = 0.0f;
    Creature* pickNearest = nullptr;
    uint32 tested = 0;
    for (uint32 k = 0; k <= 6 && !found; ++k)
        for (float sign : { 1.0f, -1.0f })
        {
            float const rel = wantRel + sign * float(k) * float(M_PI) / 6.0f;
            float x, y, z;
            if (picker.MeleeGround(target, reach, target->GetOrientation() + rel, x, y, z)
                && z >= target->GetPositionZ() - BOT_LEDGE_DROP_Z_YD
                && picker.Sees(target, x, y, z) && !picker.InTeleportTrigger(x, y, z)
                && (!_meleeGateFailedSet || _meleeGateFailed.GetExactDist(x, y, z) > BOT_MELEE_GATE_FAILED_YD))
            {
                ++tested;
                Creature* n = nullptr;
                float m = 0.0f;
                if (sBotDungeonMgr->MemberSpotClear(me, x, y, z, n, m) && MeleeGateReaches(me, x, y, z))
                {
                    px = x, py = y, pz = z, pickMargin = m, pickNearest = n, offDeg = float(k) * 30.0f;
                    found = true;
                    break;
                }
            }
            if (k == 0 || k == 6)
                break;   // one point for the wanted angle and for its opposite
        }

    // None: a member standing inside a radius steps out of it (away from the creature that reaches it, the shortest
    // step first); one standing clear stands.
    bool stepped = false;
    if (!found)
    {
        Creature* hereNearest = nullptr;
        float hereMargin = 0.0f;
        if (!sBotDungeonMgr->MemberSpotClear(me, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), hereNearest, hereMargin)
            && hereNearest)
        {
            float const away = hereNearest->GetAbsoluteAngle(me);
            uint32 stepTests = 0;
            for (float r = 2.0f; r <= BOT_MELEE_GATE_STEP_MAX_YD && !stepped && stepTests < BOT_MELEE_GATE_STEP_MAX_TESTS; r += 2.0f)
                for (float off : { 0.0f, 0.5236f, -0.5236f, 1.0472f, -1.0472f, 1.5708f, -1.5708f })
                {
                    float x, y, z;
                    if (!picker.Ground(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), r, away + off, x, y, z)
                        || std::fabs(z - me->GetPositionZ()) > 3.0f || z < me->GetPositionZ() - BOT_LEDGE_DROP_Z_YD
                        || !me->IsWithinLOS(x, y, z + 2.0f) || picker.InTeleportTrigger(x, y, z))
                        continue;
                    if (++stepTests > BOT_MELEE_GATE_STEP_MAX_TESTS)
                        break;
                    Creature* n = nullptr;
                    float m = 0.0f;
                    if (sBotDungeonMgr->MemberSpotClear(me, x, y, z, n, m) && MeleeGateReaches(me, x, y, z))
                    {
                        px = x, py = y, pz = z, pickMargin = m, pickNearest = n;
                        stepped = true;
                        break;
                    }
                }
            tested += stepTests;
        }
    }

    MotionMaster* const motion = me->GetMotionMaster();
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    _meleeChaseGenerator = nullptr;
    if (found || stepped)
    {
        _meleeGateSpotSet = true;
        _meleeGateHeld = !found;
        _meleeGateSpot.Relocate(px, py, pz);
        if (me->GetExactDist(px, py, pz) > 0.5f)
            {
                float dx = px, dy = py, dz = pz;
                BotEncounter::DetourFor(me, dx, dy, dz);
                if (MayMove(MoveOwner::Stand, "melee_spot"))
                    motion->MovePoint(0, dx, dy, dz);
            }
        else if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
        {
            motion->MoveIdle();
            me->StopMoving();
        }
    }
    else
    {
        _meleeGateSpotSet = false;
        _meleeGateHeld = true;
        if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
        {
            motion->MoveIdle();
            me->StopMoving();
        }
    }
    FaceForAction(me, target);

    // One row per refusal; a routine re-pick only when it leaves the bot out of melee reach.
    if (!*why && (found || wasHeld))
        return;
    BotEvent row("Group", "pull", "melee_gate");
    row.Bot(me).Str("what", found ? "spot" : (stepped ? "step_out" : "stand")).Str("why", *why ? why : "repick")
        .Str("target", target->GetName()).UInt("target_entry", target->GetEntry())
        .Real("test_x", testX).Real("test_y", testY).Real("test_z", testZ);
    if (Group const* group = me->GetGroup())
        row.Str("group", group->GetGUID().ToString());
    if (nearest)
        row.UInt("nearest_entry", nearest->GetEntry()).Str("nearest_name", nearest->GetName())
            .UInt("nearest_spawn", uint32(nearest->GetSpawnId())).Real("nearest_yd", nearest->GetExactDist2d(testX, testY))
            .Real("nearest_aggro_yd", nearest->GetAttackDistance(me)).Real("margin_yd", margin)
            .Real("bot_yd3d", nearest->GetExactDist(me))
            .Real("core_aggro_yd", nearest->GetAttackDistance(me) + nearest->GetCombatReach() + me->GetCombatReach());
    row.UInt("tested", tested);
    if (!std::strcmp(why, "ledge_drop"))
        row.Str("drop_rule", _meleeGateDropRule).Real("drop_dz", _meleeGateDropDz).UInt("drop_back_path_type", _meleeGateDropBackType)
            .UInt("spline_points", _meleeGateDropPoints).Real("bot_z", me->GetPositionZ()).Real("target_z", target->GetPositionZ());
    if (found || stepped)
    {
        row.Real("x", px).Real("y", py).Real("z", pz).Real("walk_yd", me->GetExactDist(px, py, pz)).Real("angle_off_deg", offDeg)
            .Real("victim_yd", target->GetExactDist(px, py, pz));
        if (pickNearest)
            row.Str("pick_nearest_name", pickNearest->GetName()).Real("pick_margin_yd", pickMargin)
                .Real("pick_nearest_yd3d", pickNearest->GetExactDist(px, py, pz));
    }
    row.Emit();
}

bool BotAI::MeleeChaseSpotReaches(Unit* target, float const* angle, uint32& pathType, float& endTargetYd, bool& unsafe,
    bool* crossesNoGo, Position* spot)
{
    // The chase generator's own destination (`ChaseMovementGenerator::Update`): the near point at the angle at contact
    // distance, its ground recovered from above the target; without an angle the target's centre.
    float x, y, z;
    if (angle)
    {
        target->GetNearPoint(me, x, y, z, CONTACT_DISTANCE, target->ToAbsoluteAngle(*angle));
        PathGenerator::RecoverGroundSurface(me, x, y, target->GetPositionZ(), z);
    }
    else
        target->GetPosition(x, y, z);
    if (spot)
        spot->Relocate(x, y, z);
    PathGenerator path(me);
    bool const ok = path.CalculatePath(x, y, z, false);
    pathType = uint32(path.GetPathType());
    Movement::PointsArray const& points = path.GetPath();
    G3D::Vector3 const end = points.empty() ? G3D::Vector3(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()) : points.back();
    endTargetYd = target->GetExactDist(end.x, end.y, end.z);

    // Neither the walk nor its end enters the encounter's no-go disk or a ground hazard of the fight.
    unsafe = false;
    bool crosses = false;
    BotEncounter::NoGo noGo;
    if (BotEncounter::ActiveNoGo(me, noGo))
    {
        float const clearance = me->GetCombatReach() + 1.0f;
        float wx = 0.0f;
        float wy = 0.0f;
        for (std::size_t i = 1; i < points.size() && !crosses; ++i)
            crosses = BotEncounter::InsideNoGo(noGo, points[i].x, points[i].y, clearance)
                || BotEncounter::NoGoDetour(noGo, clearance, points[i - 1].x, points[i - 1].y, points[i].x, points[i].y, wx, wy);
        unsafe = crosses
            || EncounterSpotInHazard(me, BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE), noGo.Rule, end.x, end.y, 0.5f);
    }
    bool const reaches = ok && !(pathType & PATHFIND_NOPATH) && endTargetYd <= me->GetMeleeRange(target) - 0.5f;
    // A path that reaches but runs through the disk: the walk round it (`EncounterMoveTo`) gets there.
    if (crossesNoGo)
        *crossesNoGo = reaches && crosses
            && !EncounterSpotInHazard(me, BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE), noGo.Rule, end.x, end.y, 0.5f);
    return reaches && !unsafe;
}

void BotAI::MeleeReachFallback(Unit* target, float& wantAngle, float& wantTolerance, bool& wantBehind)
{
    uint32 wantType = 0;
    float wantEndYd = 0.0f;
    bool wantUnsafe = false;
    if (MeleeChaseSpotReaches(target, &wantAngle, wantType, wantEndYd, wantUnsafe))
    {
        _meleeFallback.Detour = false;
        // The spot is reached, yet the chase stands: the row names what holds it (the chase is re-issued as before).
        uint32 const now = getMSTime();
        if (getMSTimeDiff(_meleeFallback.LogMs, now) >= 10000)
        {
            _meleeFallback.LogMs = now;
            MovementGenerator const* const active = me->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "melee_spot_stuck").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Real("angle_deg", wantAngle * (180.0f / float(M_PI))).UInt("path_type", wantType)
                .Real("end_target_yd", wantEndYd).Real("distance", me->GetExactDist(target)).Real("melee_range", me->GetMeleeRange(target))
                .UInt("active_type", uint32(me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE)))
                .Bool("ours", static_cast<void const*>(active) == _meleeChaseGenerator).Bool("rooted", me->HasUnitState(UNIT_STATE_ROOT))
                .Bool("casting", me->HasUnitState(UNIT_STATE_CASTING)).Bool("cast_holds", me->IsMovementPreventedByCasting())
                .Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Emit();
        }
        return;
    }

    // The spots round the target in the order they are preferred: behind, the flanks, the front quarters, the front.
    struct Spot
    {
        float Angle, Tolerance;
    };
    Spot const spots[] = {
        { float(M_PI), BOT_MELEE_BEHIND_TOLERANCE },
        { float(M_PI) * 0.75f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.25f, BOT_DPS_MELEE_SIDE_TOLERANCE },
        { float(M_PI) * 0.5f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.5f, BOT_DPS_MELEE_SIDE_TOLERANCE },
        { float(M_PI) * 0.25f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.75f, BOT_DPS_MELEE_SIDE_TOLERANCE },
        { 0.0f, BOT_DPS_MELEE_SIDE_TOLERANCE },
    };
    uint32 tested = 0;
    int32 pick = -1;
    bool plain = false;
    uint32 pickType = 0;
    float pickEndYd = 0.0f;
    // The first spot whose path reaches it only through the no-go disk: walked to round the disk when nothing else reaches.
    bool detour = false;
    Position detourSpot;
    auto test = [&](float const* angle)
    {
        bool unsafe = false;
        bool crosses = false;
        Position spot;
        bool const reaches = MeleeChaseSpotReaches(target, angle, pickType, pickEndYd, unsafe, &crosses, &spot);
        if (!reaches && crosses && !detour)
        {
            detour = true;
            detourSpot = spot;
        }
        return reaches;
    };
    {
        bool unsafe = false;
        bool crosses = false;
        Position spot;
        uint32 type = 0;
        float endYd = 0.0f;
        MeleeChaseSpotReaches(target, &wantAngle, type, endYd, unsafe, &crosses, &spot);
        if (crosses)
        {
            detour = true;
            detourSpot = spot;
        }
    }
    for (int32 i = 0; i < int32(std::size(spots)) && pick < 0; ++i)
    {
        if (std::fabs(spots[i].Angle - wantAngle) < 0.01f)
            continue;
        ++tested;
        if (test(&spots[i].Angle))
            pick = i;
    }
    if (pick < 0)
        plain = test(nullptr);

    char const* const chosen = pick >= 0 ? "spot" : plain ? "plain" : detour ? "detour" : "none";
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "melee_spot_unreached").Str("target", target->GetName())
        .UInt("entry", target->GetEntry()).Real("angle_deg", wantAngle * (180.0f / float(M_PI))).UInt("path_type", wantType)
        .Real("end_target_yd", wantEndYd).Bool("unsafe", wantUnsafe).Real("distance", me->GetExactDist(target))
        .Real("melee_range", me->GetMeleeRange(target)).Str("chosen", chosen)
        .Real("chosen_angle_deg", pick >= 0 ? spots[pick].Angle * (180.0f / float(M_PI)) : -1.0f)
        .UInt("chosen_path_type", pickType).Real("chosen_end_target_yd", pickEndYd).UInt("tested", tested)
        .Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Real("target_x", target->GetPositionX())
        .Real("target_y", target->GetPositionY()).Real("detour_x", detour ? detourSpot.GetPositionX() : 0.0f)
        .Real("detour_y", detour ? detourSpot.GetPositionY() : 0.0f).Emit();
    _meleeFallback.Detour = pick < 0 && !plain && detour;
    if (_meleeFallback.Detour)
    {
        _meleeFallback.Target = target->GetGUID();
        _meleeFallback.TargetPos = target->GetPosition();
        _meleeFallback.DetourSpot = detourSpot;
        _meleeFallback.Plain = false;
        _meleeFallback.Angle = wantAngle;
        _meleeFallback.Tolerance = wantTolerance;
        return;
    }
    if (pick < 0 && !plain)
        return;

    _meleeFallback.Target = target->GetGUID();
    _meleeFallback.TargetPos = target->GetPosition();
    _meleeFallback.Plain = plain;
    if (plain)
        wantBehind = false;
    else
    {
        _meleeFallback.Angle = spots[pick].Angle;
        _meleeFallback.Tolerance = spots[pick].Tolerance;
        wantAngle = spots[pick].Angle;
        wantTolerance = spots[pick].Tolerance;
    }
}

bool BotAI::ChaseFallsShort(Unit* target)
{
    uint32 const now = getMSTime();
    if (target->GetGUID() == _chaseShortTarget && now < _chaseShortTestMs)
        return _chaseShort;
    if (target->GetGUID() != _chaseShortTarget)
        _chaseShortLogged = false;
    _chaseShortTarget = target->GetGUID();
    _chaseShortTestMs = now + 2000;

    PathGenerator path(me);
    bool const ok = path.CalculatePath(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), false);
    G3D::Vector3 const end = path.GetPath().empty() ? path.GetActualEndPosition() : path.GetPath().back();
    float const gap = target->GetExactDist(end.x, end.y, end.z);
    uint32 const type = uint32(path.GetPathType());
    _chaseShort = (!ok || (type & (PATHFIND_INCOMPLETE | PATHFIND_NOPATH))) && gap > me->GetMeleeRange(target);
    if (_chaseShort && !_chaseShortLogged)
    {
        _chaseShortLogged = true;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "chase_short").Str("target", target->GetName())
            .UInt("entry", target->GetEntry()).UInt("path_type", type).UInt("polys", uint32(path.GetPolyLength()))
            .Real("end_gap", gap).Real("distance", me->GetExactDist(target)).Real("dz", target->GetPositionZ() - me->GetPositionZ()).Emit();
    }
    return _chaseShort;
}

bool BotAI::SpotInHarmfulLiquid(float x, float y, float z) const
{
    BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(me, x, y, z);
    return liquid.Contact && liquid.Harmful;
}

bool BotAI::UpdateMeleeDrySpot(Unit* target, float wantRel, bool isTank)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Avoid.Hazards", true) || me->IsImmuneToEnvironmentalDamage() || me->GetTransport()
        || me->GetVehicle())
    {
        _meleeDry = MeleeDrySpot();
        return false;
    }

    uint32 const now = getMSTime();
    MotionMaster* const motion = me->GetMotionMaster();
    auto release = [&](char const* why)
    {
        if (!_meleeDry.Has)
            return;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "melee_dry_release").Str("why", why)
            .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Emit();
        _meleeDry.Has = false;
        _meleeChaseGenerator = nullptr;     // the chase is installed again
    };
    auto hold = [&]()
    {
        if (me->GetExactDist2d(_meleeDry.X, _meleeDry.Y) > 1.0f)
            EncounterMoveTo(_meleeDry.X, _meleeDry.Y, _meleeDry.Z, "melee_dry_spot");
        else if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        {
            motion->MoveIdle();
            me->StopMoving();
        }
        _meleeChaseGenerator = nullptr;
        FaceForAction(me, target);
        return true;
    };

    // A hold of another target, or of a target that moved or turned since the pick, is tested again at once.
    if (_meleeDry.Has)
    {
        float turned = std::fabs(Position::NormalizeOrientation(target->GetOrientation() - _meleeDry.TargetPos.GetOrientation()));
        if (turned > float(M_PI))
            turned = 2.0f * float(M_PI) - turned;
        // An edge hold (the target out in the liquid, moving in it) is tested on its own cadence only.
        if (_meleeDry.Target != target->GetGUID()
            || (!_meleeDry.Edge && (target->GetExactDist2d(&_meleeDry.TargetPos) > 2.0f || turned > float(M_PI_4))))
        {
            _meleeDry.Has = false;
            _meleeDry.TestMs = 0;
        }
    }
    if (_meleeDry.Target != target->GetGUID())
        _meleeDry.TestMs = 0;
    if (now < _meleeDry.TestMs)
        return _meleeDry.Has ? hold() : false;
    _meleeDry.TestMs = now + (_meleeDry.Has ? 1000 : 250);

    BotSpotPicker picker(me);
    Map* const map = me->GetMap();
    float const tx = target->GetPositionX(), ty = target->GetPositionY(), tz = target->GetPositionZ();
    float const reach = std::max(0.5f, target->GetCombatReach() + me->GetCombatReach() * 0.5f);
    float const meleeRange = me->GetMeleeRange(target);
    // The ground of a melee spot on \a bearing: the target's floor or one above it in reach (`MeleeGround`), else the floor
    // under a unit that hovers or flies over it.
    auto ground = [&](float radius, float bearing, float& x, float& y, float& z)
    {
        if (picker.MeleeGround(target, radius, bearing, x, y, z))
            return true;
        x = tx + radius * std::cos(bearing);
        y = ty + radius * std::sin(bearing);
        z = map->GetHeight(me->GetPhaseShift(), x, y, tz + 2.0f, true, 50.0f);
        return std::isfinite(z) && z > INVALID_HEIGHT;
    };

    // The spot the chase takes: melee reach on the wanted bearing.
    {
        float x, y, z;
        bool const wet = ground(reach, Position::NormalizeOrientation(target->GetOrientation() + wantRel), x, y, z)
            && SpotInHarmfulLiquid(x, y, z);
        if (!wet)
        {
            release("chase_spot_dry");
            return false;
        }
    }

    // A dry spot: no harmful liquid at it nor a yard round it, where the liquid's edge runs between cells.
    auto dry = [&](float x, float y, float z)
    {
        if (SpotInHarmfulLiquid(x, y, z))
            return false;
        for (uint32 k = 0; k < 4; ++k)
        {
            float const a = float(k) * float(M_PI) * 0.5f;
            if (SpotInHarmfulLiquid(x + std::cos(a), y + std::sin(a), z))
                return false;
        }
        return true;
    };
    // The front arc of a target a non-tank stands out of (its cleaves and parries), taken last.
    auto frontPenalty = [&](float x, float y)
    {
        if (isTank)
            return 0.0f;
        float rel = std::fabs(Position::NormalizeOrientation(target->GetAbsoluteAngle(x, y) - target->GetOrientation()));
        if (rel > float(M_PI))
            rel = 2.0f * float(M_PI) - rel;
        return rel < float(M_PI_4) ? 30.0f : 0.0f;
    };

    struct Candidate
    {
        float X, Y, Z, Score;
        bool Current;
    };
    std::vector<Candidate> candidates;
    if (me->IsWithinMeleeRange(target) && dry(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()))
        candidates.push_back({ me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), frontPenalty(me->GetPositionX(), me->GetPositionY()), true });
    std::vector<float> radii = { reach };
    if (meleeRange - 1.0f > reach + 0.5f)
        radii.push_back(meleeRange - 1.0f);
    constexpr uint32 DRY_BEARINGS = 16;
    for (float r : radii)
        for (uint32 i = 0; i < DRY_BEARINGS; ++i)
        {
            float x, y, z;
            float const bearing = float(i) * 2.0f * float(M_PI) / float(DRY_BEARINGS);
            if (!ground(r, bearing, x, y, z) || target->GetExactDist(x, y, z) > meleeRange - 0.3f || !dry(x, y, z))
                continue;
            candidates.push_back({ x, y, z, me->GetExactDist2d(x, y) + frontPenalty(x, y), false });
        }
    std::sort(candidates.begin(), candidates.end(), [](Candidate const& a, Candidate const& b) { return a.Score < b.Score; });

    // The walk to a spot is complete, ends at it and does not dip into the liquid on the way.
    auto walkable = [&](float x, float y, float z)
    {
        PathGenerator path(me);
        if (!path.CalculatePath(x, y, z, false)
            || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)))
            return false;
        Movement::PointsArray const& points = path.GetPath();
        if (points.empty() || std::hypot(points.back().x - x, points.back().y - y) > 1.5f
            || path.GetPathLength() > me->GetExactDist2d(x, y) * 2.0f + 10.0f)
            return false;
        for (size_t i = 1; i < points.size(); ++i)
        {
            G3D::Vector3 const& from = points[i - 1];
            G3D::Vector3 const& to = points[i];
            uint32 const steps = std::max<uint32>(1, uint32((to - from).length()));
            for (uint32 step = 1; step <= steps; ++step)
            {
                G3D::Vector3 const at = from + (to - from) * (float(step) / float(steps));
                if (SpotInHarmfulLiquid(at.x, at.y, at.z))
                    return false;
            }
        }
        return true;
    };

    constexpr uint32 DRY_MAX_PATHS = 6;
    uint32 tried = 0;
    Candidate const* pick = nullptr;
    for (Candidate const& c : candidates)
    {
        if (c.Current || (picker.Sees(target, c.X, c.Y, c.Z) && !picker.InTeleportTrigger(c.X, c.Y, c.Z) && walkable(c.X, c.Y, c.Z)))
        {
            pick = &c;
            break;
        }
        if (!c.Current && ++tried >= DRY_MAX_PATHS)
            break;
    }

    bool edge = false;
    float px = 0.0f, py = 0.0f, pz = 0.0f;
    if (pick)
    {
        px = pick->X, py = pick->Y, pz = pick->Z;
    }
    else
    {
        // No dry spot in reach: the dry edge nearest the target when it is nearer the target than the bot and a short walk
        // away, else where the bot stands when that is dry. A target far out in the liquid is not walked after.
        constexpr float DRY_EDGE_MAX_WALK_YD = 15.0f;
        edge = true;
        float gz = map->GetHeight(me->GetPhaseShift(), tx, ty, tz + 2.0f, true, 50.0f);
        if (!std::isfinite(gz) || gz <= INVALID_HEIGHT)
            gz = tz;
        BotHazard::LiquidExit const exit = BotHazard::FindDryPointNear(me, tx, ty, gz);
        bool const herePlain = dry(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        if (exit.Found && me->GetExactDist(exit.X, exit.Y, exit.Z) <= DRY_EDGE_MAX_WALK_YD
            && (!herePlain || target->GetExactDist(exit.X, exit.Y, exit.Z) + 1.0f < me->GetExactDist(target)) && walkable(exit.X, exit.Y, exit.Z))
            px = exit.X, py = exit.Y, pz = exit.Z;
        else if (herePlain)
            px = me->GetPositionX(), py = me->GetPositionY(), pz = me->GetPositionZ();
        else
        {
            release("no_dry_spot");
            return false;
        }
    }

    bool const moved = !_meleeDry.Has || std::hypot(px - _meleeDry.X, py - _meleeDry.Y) > 1.0f || edge != _meleeDry.Edge;
    _meleeDry.Has = true;
    _meleeDry.Edge = edge;
    _meleeDry.Target = target->GetGUID();
    _meleeDry.TargetPos = target->GetPosition();
    _meleeDry.X = px;
    _meleeDry.Y = py;
    _meleeDry.Z = pz;
    if (moved && now >= _meleeDry.LogMs)
    {
        _meleeDry.LogMs = now + 2000;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", edge ? "melee_dry_edge" : "melee_dry_spot")
            .Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("want_deg", wantRel * (180.0f / float(M_PI))).Real("spot_x", px).Real("spot_y", py).Real("spot_z", pz)
            .Real("spot_target_yd", target->GetExactDist(px, py, pz)).Real("melee_range", meleeRange)
            .UInt("candidates", uint32(candidates.size())).UInt("paths", tried).Bool("tank", isTank).Emit();
    }

    // At the edge a melee damage dealer takes another enemy of the fight whose melee spot towards it is dry, at most once per
    // give-back window: a target the assist hands back within it (a raid mark) is fought from the edge.
    if (edge && !isTank && !IsMeleeHealer(me) && (!_meleeDryLeftUntilMs || now >= _meleeDryLeftUntilMs))
    {
        Unit* best = nullptr;
        float bestYd = 40.0f;
        auto consider = [&](Unit* unit)
        {
            if (!unit || unit == target || !unit->IsAlive() || !unit->IsInCombat() || !IsAssistTargetInReach(unit))
                return;
            float const yd = me->GetExactDist(unit);
            if (yd >= bestYd)
                return;
            float x, y, z;
            float const toward = unit->GetAbsoluteAngle(me);
            float const r = std::max(0.5f, unit->GetCombatReach() + me->GetCombatReach() * 0.5f);
            if (!picker.MeleeGround(unit, r, toward, x, y, z) || !dry(x, y, z))
                return;
            best = unit;
            bestYd = yd;
        };
        for (Unit* attacker : me->getAttackers())
            consider(attacker);
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* member = reference.GetSource())
                    if (member != me && member->IsAlive() && member->IsInMap(me))
                        consider(member->GetVictim());
        if (best)
        {
            BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("target", best->GetName())
                .UInt("entry", best->GetEntry()).Str("reason", "dry_melee").Str("left", target->GetName()).Emit();
            _meleeDryLeft = target->GetGUID();
            _meleeDryLeftUntilMs = now + BOT_MELEE_DRY_GIVE_BACK_MS;
            _assistTarget = best->GetGUID();
            _assistTargetSinceMs = now;
            me->Attack(best, !StealthHoldsMelee(me, best));
            if (!me->IsInCombatWith(best))
                me->SetInCombatWith(best);
            _meleeDry = MeleeDrySpot();
            _meleeChaseGenerator = nullptr;
            return true;
        }
    }
    return hold();
}

namespace
{
    float SplineLeftYd(Player const* bot);
}

void BotAI::UpdateCombatPosture(Unit* target, Player* anchor)
{
    MotionMaster* const motion = me->GetMotionMaster();
    bool const chasing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;

    CombatPosture const posture = ResolveCombatPosture(me);

    // The band the posture holds. Melee is the game's own melee range and nothing
    // else: a fixed yardage is wrong for a big model (bots would park
    // ~5 yd out with a victim and no damage), and it needs no band because
    // `MoveChase`'s default range is that range.
    float minRange = 0.0f;
    float maxRange = 0.0f;

    bool const isTank = sBotLfgMgr->IsPartyTank(me);
    // The tank's count of its attackers standing in melee reach outside its front arc
    // (K of M on the posture line); -1 while the posture is not melee.
    int32 tankBehind = -1;
    uint32 tankAttackers = 0;

    // While the run's tank pulls a target out of an encounter boss's aggro radius by line of sight
    // (`BotDungeonMgr::TankSightPull`), every other member stands with it on the point out of the target's sight, so the
    // target walks out of the radius to whichever of them it is on.
    if (!isTank)
    {
        float sx = 0.0f, sy = 0.0f, sz = 0.0f;
        // The sight pull's point, or the member's shelter spot while the party shelters from an instance hazard.
        if (sBotDungeonMgr->SightPullSpot(me, sx, sy, sz) || sBotDungeonMgr->ShelterSpot(me, target, sx, sy, sz))
        {
            _meleeChaseGenerator = nullptr;
            MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
            if (me->GetExactDist(sx, sy, sz) > 1.0f)
            {
                if ((active != POINT_MOTION_TYPE || !me->isMoving()) && MayMove(MoveOwner::Stand, "posture_stand"))
                    motion->MovePoint(0, sx, sy, sz, true);
            }
            else
            {
                if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
                {
                    motion->MoveIdle();
                    me->StopMoving();
                }
                FaceForAction(me, target);
            }
            return;
        }
    }

    if (posture == CombatPosture::Melee)
    {
        uint32 const now = getMSTime();
        bool const inReach = me->IsWithinMeleeRange(target);

        if (isTank)
        {
            tankAttackers = uint32(me->getAttackers().size());
            tankBehind = int32(CountTankAttackersBehind());
        }

        // The tank's step back is a point move; the chase below would cancel it.
        bool const stepping = _tankStepActive
            && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
        if (!stepping)
            _tankStepActive = false;

        // In a dungeon run the tank holds the fight at the spot it picked when the pull opened, and
        // does not chase a target standing where an un-engaged creature's aggro radius reaches.
        // A target whose point the hold refuses for an encounter boss's aggro radius is chased through the
        // melee gate (`tankGated`) once the spot's wait is over, the way a melee member's chase is.
        // A tank given a soak order walks into the impact before anything else places it.
        if (isTank && UpdateTankSoakOrder(target))
            return;
        // An encounter with a stand: the boss's tank holds it there, the other tank stands with the melee.
        if (!stepping && isTank && UpdateEncounterTankStand(target))
            return;
        // A melee member's target near an encounter's no-go disk: a spot round it outside the disk.
        if (!stepping && !isTank && UpdateEncounterMeleeRim(target))
            return;
        // A tank given a home order waits in reach of a still boss's home while the script holds the boss away.
        if (!stepping && isTank && UpdateTankHomeOrder())
            return;
        // A pair stand order: the spot whose melee reaches both bosses.
        if (!stepping && UpdateEncounterPairStand(target))
            return;

        bool tankGated = false;
        if (!stepping && isTank && sBotDungeonMgr->TankHoldsSpot(me, target, &tankGated))
            return;

        if (!stepping && isTank && TankStepBack(target, inReach, uint32(tankBehind), tankAttackers))
            return;

        if (!stepping)
        {
            AbstractFollower* const chase = chasing
                ? dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE))
                : nullptr;

            // A melee damage dealer whose target is attacking someone else takes the spot
            // behind it (out of its parry/block arc and its frontal cleaves). `AbstractFollower`
            // does not expose a chase's angle, so the angle state of the chase this branch last
            // installed - and that chase itself - are remembered: a chase someone else installed,
            // or one of another target, is not ours and is replaced; ours is never re-issued
            // while it holds (`MoveChase` restarts the generator).
            Unit* const targetVictim = target->GetVictim();
            bool wantBehind = !isTank && targetVictim && targetVictim != me
                && sConfigMgr->GetBoolDefault("Bot.Combat.MeleeBehind", true, true);
            bool const ownChase = chase && chase->GetTarget() == target
                && static_cast<MovementGenerator const*>(_meleeChaseGenerator)
                    == motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
            bool const installedBehind = ownChase && _meleeChaseBehind;
            bool const stuck = me->IsStopped() && now >= _nextMeleeChaseRetryMs;

            // In an instance with a live party healer the angle is the first spot at melee reach that
            // sees the healer (behind first, never in the front arc; `PickMeleeDpsAngle`); elsewhere behind.
            float wantAngle = float(M_PI);
            float wantTolerance = BOT_MELEE_BEHIND_TOLERANCE;
            if (wantBehind)
                PickMeleeDpsAngle(target, wantAngle, wantTolerance);
            else
                _dpsSpot = DpsSpot();
            // A spot the navmesh does not reach from here (`MeleeReachFallback`) is replaced by the reachable spot it picked
            // while the target stands where it stood at the pick.
            if (_meleeFallback.Target != target->GetGUID() || target->GetExactDist2d(&_meleeFallback.TargetPos) > 3.0f)
            {
                _meleeFallback.Target.Clear();
                _meleeFallback.Detour = false;
            }
            else if (_meleeFallback.Detour)
            {
                // Every spot the navmesh reaches lies across the no-go disk: the walk goes round it to that spot until a
                // spot is reached without crossing (re-tested every two seconds) or the bot is in reach.
                if (inReach)
                    _meleeFallback.Detour = false;
                else
                {
                    if (now >= _meleeFallback.TestMs)
                    {
                        _meleeFallback.TestMs = now + 2000;
                        float testAngle = wantAngle;
                        float testTolerance = wantTolerance;
                        bool testBehind = true;
                        MeleeReachFallback(target, testAngle, testTolerance, testBehind);
                    }
                    if (_meleeFallback.Detour)
                    {
                        EncounterMoveTo(_meleeFallback.DetourSpot.GetPositionX(), _meleeFallback.DetourSpot.GetPositionY(),
                            _meleeFallback.DetourSpot.GetPositionZ(), "melee_detour");
                        return;
                    }
                }
            }
            if (_meleeFallback.Target == target->GetGUID() && !_meleeFallback.Detour && wantBehind)
            {
                if (_meleeFallback.Plain)
                    wantBehind = false;
                else
                {
                    wantAngle = _meleeFallback.Angle;
                    wantTolerance = _meleeFallback.Tolerance;
                }
            }
            // In a dungeon run a non-tank's chase point keeps out of un-engaged aggro radii. So do
            // the ends of the chase's moves and the spot it stands on; a refusal hands the bot's movement for this target
            // to the gate (a tested spot at melee reach, a step out, or a stand: `MeleeGateHolds`).
            if ((!isTank || tankGated) && MeleeGateHolds(target, wantBehind ? wantAngle : target->GetRelativeAngle(me)))
                return;

            // A chase whose spot lies in a liquid that hurts the bot takes the nearest dry spot in reach instead; the liquid
            // step-out would take the bot back out of it, and the chase in again.
            if (UpdateMeleeDrySpot(target, wantBehind ? wantAngle : target->GetRelativeAngle(me), isTank))
                return;

            // A chase whose navmesh path ends short of the target (Shadowfang Keep's loft over the upper hallway:
            // the walk down is INCOMPLETE and its end is the loft) takes the nav link that joins the two floors, the way the
            // follow does: the hop from a mouth, else the walk to the near mouth of the link whose far side reaches the
            // target. A hop then owns the movement (UpdateInstanceParty returns on IsCrossing before the assist); a held
            // approach is driven from here every tick, ahead of the chase it replaces. ChaseFallsShort is cached 2 s, the
            // crossing's mouth gate and re-probe and the approach's probe cadence bound the rest.
            if (!inReach && ChaseFallsShort(target)
                && (sBotDungeonMgr->TryNavLinkCross(me, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase")
                    || (_chaseApproachHeld = sBotDungeonMgr->TryNavLinkApproach(me, target->GetPositionX(), target->GetPositionY(),
                        target->GetPositionZ(), "chase", target->GetGUID()))))
            {
                _meleeChaseGenerator = nullptr;
                return;
            }
            if (_chaseApproachHeld)
            {
                _chaseApproachHeld = false;
                sBotDungeonMgr->ReleaseChaseApproach(me, inReach ? "in_reach" : "chase_reaches");
            }
            // A walk to the victim of 10 yd or more spends a ready gap closer, leap or speed spell on the way
            // (`UseWalkAbility`); a charge or leap lands the bot at the victim and the chase goes on from there.
            if (!inReach && std::max(me->GetExactDist2d(target) - target->GetCombatReach(), SplineLeftYd(me)) >= 10.0f
                && MayMove(MoveOwner::Assist, "posture_chase"))
                UseWalkAbility(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase", false, target);
            // The installed angled chase stands out of melee reach: its spot may be off the navmesh or its path may end short
            // (the behind spot of an Echo of Jawae at the floor's edge), so the chase computes no move and the bot casts from
            // where it stands. Another spot round the target that the navmesh reaches is taken instead.
            if (wantBehind && installedBehind && stuck && !inReach && std::fabs(_meleeChaseAngle - wantAngle) < 0.01f
                && now >= _meleeFallback.TestMs)
            {
                _meleeFallback.TestMs = now + 2000;
                MeleeReachFallback(target, wantAngle, wantTolerance, wantBehind);
            }
            bool const installedAngle = installedBehind && std::fabs(_meleeChaseAngle - wantAngle) < 0.01f;

            bool issue = false;
            if (wantBehind)
            {
                bool const behindOkay = ChaseAngle(wantAngle, wantTolerance)
                    .IsAngleOkay(target->GetRelativeAngle(me));
                issue = (!installedAngle && now >= _nextMeleeChaseRetryMs)
                    || (installedAngle && stuck && (!inReach || !behindOkay));
            }
            else
            {
                // The target turned on the bot (or the key is off, or this is the tank): the plain
                // melee chase, which a mutual chase would have reduced the angled one to anyway.
                issue = installedBehind
                    || (!inReach && (!chase || chase->GetTarget() != target || stuck));
            }

            if (issue)
            {
                // An installed chase may be motionless after its spline is rejected,
                // and a chase of the *previous* assist target must not hold this one
                // at a distance. Retry at most every two seconds while stuck.
                // A chase whose navmesh path ends short of the target (a tank on a ledge over its enemy, the corridor down longer than the
                // 74-polygon search) is steered along the wider search's way instead.
                bool const steered = !MayMove(MoveOwner::Assist, "posture_chase") || BotSteer::SteerBeyondHorizon(me, target, "chase");
                if (!steered && !inReach && ChaseFallsShort(target))
                    BotSteer::MoveTo(me, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase_short", nullptr, 5.0f);
                else if (!steered)
                {
                    if (wantBehind)
                    {
                        if (!installedBehind)
                            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "take_spot_behind").Str("target", target->GetName())
                                .UInt("entry", target->GetEntry()).Str("victim", targetVictim ? targetVictim->GetName() : std::string("none")).Emit();
                        motion->MoveChase(target, {}, ChaseAngle(wantAngle, wantTolerance));
                    }
                    else
                        motion->MoveChase(target);
                    _meleeChaseGenerator = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
                    _meleeChaseBehind = wantBehind;
                    _meleeChaseAngle = wantAngle;
                }
                _nextMeleeChaseRetryMs = now + 2000;
            }
        }
    }
    else
    {
        // The healer stands no further out than it can heal from (the same heal reach the heal target gate
        // measures against); a ranged damage dealer no further than its spells reach.
        maxRange = PostureReach(me, posture);
        minRange = maxRange * BOT_COMBAT_BAND_MIN;

        // In an instance, in a group, a ranged damage dealer or the healer stands where it is while it
        // sees and reaches the units it has to, and moves only when it lost one (`UpdateStandSpot`): no band, no
        // spot re-picked on the fight's moves.
        // A ranged damage dealer or the ranged healer whose casts at the target an interference cloud refuses
        // stands in the cloud with it (`UpdateInterferenceClose`) instead of at its band, stand spot or healer spot.
        if ((posture == CombatPosture::Ranged || posture == CombatPosture::Healer) && UpdateInterferenceClose(target))
            maxRange = minRange = 0.0f;
        else if (UpdateStandSpot(target, posture))
            maxRange = minRange = 0.0f;
        // Elsewhere the party healer stands at a spot anchored on the party's tank, not on the enemy
        // band. No anchor or no spot leaves the band below in charge.
        else if (posture == CombatPosture::Healer && UpdateHealerSpot(target))
            maxRange = minRange = 0.0f;
        else
        {
            // Its own bearing on the party's arc, re-centred on the *enemy*: that is
            // what spreads a party, and reusing the slot keeps the fight the same shape
            // as the march. The tolerance is `ChaseAngle`'s own quarter turn - a slot's
            // 0.026 rad is tight enough to be worth fighting for around a moving enemy,
            // which is a twitch rather than a formation.
            FollowSlot const slot = ResolveFollowSlot(me, anchor);
            ChaseAngle const bearing(slot.Angle, float(M_PI_4));

            float const range = me->GetDistance(target);

            // The band is a spot the bot can cast from. `ChaseMovementGenerator` places the band by
            // distance and angle only and re-reads it only when the target moves, so a spot behind a wall
            // or down a stair (the Shadowfang Keep entrance: the healer at 24.7 yd, every heal and damage
            // row refused SPELL_FAILED_LINE_OF_SIGHT for the whole pull) is kept for as long as the tank
            // holds the mob still. Out of line of sight, the bot walks the path towards the target to the
            // first point that sees it; that point's distance is then the band's near edge for this target.
            if (target->GetGUID() != _bandLosTarget)
            {
                _bandLosTarget = target->GetGUID();
                _bandLosMinRange = 0.0f;
            }
            // Only inside the band's far edge: a bot further out is the approach chase's (below), and a walk
            // back from a graveyard is not a stand.
            if (!_faceHold.Active && !me->HasUnitState(UNIT_STATE_CASTING) && range <= maxRange && getMSTime() >= _nextBandLosMs
                && !me->IsWithinLOSInMap(target) && TakeBandLineOfSight(target, maxRange))
                return;
            if (_bandLosMinRange > 0.0f)
                minRange = std::min(minRange, _bandLosMinRange);

            // The band a chase generator holds is not re-read: the bot stops where the
            // band says, and when the enemy closes to melee the generator is still the
            // active one (`chasing` stays true), so a band that is only ever issued
            // while *not* chasing can never be re-established - a ranged bot whose mob
            // walks onto it stands in melee for the rest of the fight while its own
            // posture line says it fights from 24-30 yd (live: `Bot 'Hadrian' fights
            // 'Vicious Thug' from range (24.0-30.0 yd): 0.5 yd, threat 2646.9`, the
            // healer of a Stockade run eating a pack's melee). Too far is the
            // installed chase's own job; too close is re-issued, throttled.
            bool const tooClose = range < minRange;
            uint32 const nowMs = getMSTime();
            // A facing cast in progress keeps the bot strafing (or standing) with the target in
            // front; the band is re-issued once it ends.
            // Nor while a cast is in progress - a player's cast is broken by its own movement
            // (`Spell::update`, SPELL_FAILED_INTERRUPTED), so a re-issue on every too-close tick started
            // and cancelled Mind Blast 24 times in one 20 s pull; the band re-issues once the cast ends.
            if (!_faceHold.Active && !me->HasUnitState(UNIT_STATE_CASTING)
                && ((tooClose && (!chasing || nowMs >= _nextBandRetryMs)) || (range > maxRange && !chasing)))
            {
                if (MayMove(MoveOwner::Assist, "posture_band") && !BotSteer::SteerBeyondHorizon(me, target, "chase"))
                {
                    // An approach to the band's far edge of 10 yd or more spends a ready teleport or speed spell on the way.
                    if (range > maxRange + 10.0f)
                        UseWalkAbility(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase_band", false, target);
                    motion->MoveChase(target, ChaseRange(minRange, maxRange), bearing);
                }
                _nextBandRetryMs = nowMs + BOT_COMBAT_BAND_RETRY_MS;
            }
        }
    }

    // Say where it stands, on a change of posture and then every
    // `BOT_COMBAT_POSTURE_RELOG_MS`: the live report is a question about *position*
    // ("tanks need to be in melee range ... to be effective in gaining and
    // maintaining threat"), and neither the movement generator's state nor a chase
    // order answers it. The threat read is on the same line, so "its threat
    // abilities land" is measurable from the log too.
    uint32 const now = getMSTime();
    uint8 const postureKey = uint8(posture);

    // Where the bot stands off the target's facing - the core's own reading of the two
    // positions (`GetRelativeAngle`, 0..2pi), folded to 0..180 degrees.
    float relative = target->GetRelativeAngle(me);
    if (relative > float(M_PI))
        relative = 2.0f * float(M_PI) - relative;
    float const offFacingDeg = relative * (180.0f / float(M_PI));

    // A change of the reported geometry re-states the line early: a melee bot crossing the
    // target's flank, a tank's count of attackers behind it.
    int32 const geometryKey = posture != CombatPosture::Melee ? -1
        : (tankBehind >= 0 ? tankBehind : (offFacingDeg >= 90.0f ? 1 : 0));
    bool const geometryChanged = _combatPostureLogged == postureKey && geometryKey != _combatPostureGeometry
        && getMSTimeDiff(_combatPostureLogMs, now) >= BOT_COMBAT_POSTURE_GEOMETRY_RELOG_MS;
    if (_combatPostureLogged == postureKey && !geometryChanged
        && getMSTimeDiff(_combatPostureLogMs, now) < BOT_COMBAT_POSTURE_RELOG_MS)
        return;

    _combatPostureLogged = postureKey;
    _combatPostureLogMs = now;
    _combatPostureGeometry = geometryKey;

    float const range = me->GetDistance(target);
    float const threat = ThreatManager::CanHaveThreatList(target) ? target->GetThreatManager().GetThreat(me) : 0.0f;

    if (posture == CombatPosture::Melee && tankBehind >= 0)
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "melee").Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("distance", range).Real("melee_reach", me->GetMeleeRange(target)).Real("threat", threat).Real("off_facing_deg", offFacingDeg)
            .Int("behind", tankBehind).Int("attackers", tankAttackers).Emit();
    else if (posture == CombatPosture::Melee)
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "melee").Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("distance", range).Real("melee_reach", me->GetMeleeRange(target)).Real("threat", threat).Real("off_facing_deg", offFacingDeg).Emit();

    // The raw positions behind the degrees and the count, so a reader can recompute them
    // from coordinates instead of trusting the line (no console command reads a creature's position).
    if (posture == CombatPosture::Melee)
    {
        std::string attackers;
        if (tankBehind >= 0)
            for (Unit const* attacker : me->getAttackers())
                attackers += Trinity::StringFormat(" '{}' {} ({:.2f}, {:.2f}) {}{};", attacker->GetName(),
                    attacker->GetGUID().GetCounter(), attacker->GetPositionX(), attacker->GetPositionY(),
                    attacker->IsWithinMeleeRange(me) ? "in reach" : "out of reach",
                    me->HasInArc(float(M_PI), attacker) ? ", in front" : ", behind");
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "geometry").Real("x", me->GetPositionX()).Real("y", me->GetPositionY())
            .Real("facing", me->GetOrientation()).Str("target", target->GetName()).UInt("target_guid", target->GetGUID().GetCounter())
            .Real("target_x", target->GetPositionX()).Real("target_y", target->GetPositionY()).Real("target_facing", target->GetOrientation())
            .Str("victim", target->GetVictim() ? target->GetVictim()->GetName() : std::string("none")).Str("attackers", attackers).Emit();
    }
    else
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "ranged").Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("min_yd", minRange).Real("max_yd", maxRange).Real("distance", range).Real("threat", threat).Emit();
}

uint32 BotAI::CountTankAttackersBehind() const
{
    uint32 behind = 0;
    for (Unit const* attacker : me->getAttackers())
        if (attacker->IsAlive() && attacker->IsWithinMeleeRange(me) && !me->HasInArc(float(M_PI), attacker))
            ++behind;
    return behind;
}

bool BotAI::TankStepBack(Unit* target, bool inReach, uint32 behind, uint32 attackers)
{
    // NPCBots `AdjustTankingPosition`: a tank holding two or more attackers, one of them in melee
    // reach outside its front arc, backs straight off its facing so they all come round in front.
    if (attackers < 2 || behind == 0 || !inReach || me->IsNonMeleeSpellCast(false))
        return false;

    // A tank that cannot walk (rooted, stunned, confused) or sits on a vehicle would get a point
    // move it cannot carry out, and that point move holds the melee chase off while it lasts.
    if (me->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED) || me->GetVehicle())
        return false;

    uint32 const now = getMSTime();
    if (now < _nextTankStepMs)
        return false;

    if (!sConfigMgr->GetBoolDefault("Bot.Combat.TankFrontArc", true, true))
        return false;

    _nextTankStepMs = now + urand(BOT_TANK_STEP_MIN_MS, BOT_TANK_STEP_MAX_MS);

    float const stepYd = std::max(target->GetCombatReach(), 3.0f);
    float const x0 = me->GetPositionX();
    float const y0 = me->GetPositionY();
    float const z0 = me->GetPositionZ();

    // Straight back first; a point out of line of sight tries the next of 5 rotated bearings
    // (NPCBots' 0.31 pi steps, cumulative).
    float orientation = me->GetOrientation();
    bool found = false;
    float x = x0, y = y0, z = z0;
    float floor0 = me->GetFloorZ();
    if (!(floor0 > INVALID_HEIGHT))
        floor0 = z0;
    uint32 ledgeRefused = 0;
    uint32 aggroRefused = 0;
    uint32 liquidRefused = 0;
    for (uint32 i = 0; i < 6; ++i)
    {
        if (i)
            orientation = Position::NormalizeOrientation(orientation + (i + 1) * float(M_PI) * 0.31f);

        x = x0 - stepYd * std::cos(orientation);
        y = y0 - stepYd * std::sin(orientation);
        z = z0;
        if (me->IsWithinLOS(x, y, z))
        {
            // The step stays on the floor the tank stands on; a bearing whose point resolves more than a
            // step-up off it (off a ledge, onto the floor below) is refused like one out of sight.
            me->UpdateAllowedPositionZ(x, y, z);
            if (std::fabs(z - floor0) > BotSteer::SURFACE_STEP_UP_YD)
            {
                ++ledgeRefused;
                continue;
            }
            // A step into an un-engaged creature's aggro radius is refused like one off a ledge.
            if (!sBotDungeonMgr->TankMoveAllowed(me, x, y, z, "step_back"))
            {
                ++aggroRefused;
                continue;
            }
            // So is a step into a liquid that hurts the tank: the liquid step-out walks it back at once.
            if (!me->IsImmuneToEnvironmentalDamage() && SpotInHarmfulLiquid(x, y, z))
            {
                ++liquidRefused;
                continue;
            }
            found = true;
            break;
        }
    }

    if (!found)
        return false;

    // It keeps facing its victim from the new spot (a point move turns a unit along its path).
    float const face = Position::NormalizeOrientation(std::atan2(target->GetPositionY() - y, target->GetPositionX() - x));
    {
        float dx = x, dy = y, dz = z;
        BotEncounter::DetourFor(me, dx, dy, dz);
        if (MayMove(MoveOwner::Stand, "tank_step_back"))
            me->GetMotionMaster()->MovePoint(0, dx, dy, dz, true, face);
    }
    _tankStepActive = true;

    // Diagnostic only: the point's x/y/z after UpdateAllowedPositionZ and the z it started from.
    BotEvent("Combat", "spacing", "step_back").Bot(me).Str("what", "step").Str("target", target->GetName()).UInt("entry", target->GetEntry())
        .Int("outside_arc", behind).Int("attackers", attackers).Real("step_yd", stepYd)
        .Real("dest_x", x).Real("dest_y", y).Real("dest_z", z).Real("z0", z0).UInt("ledge_refused", ledgeRefused).UInt("aggro_refused", aggroRefused).UInt("liquid_refused", liquidRefused).Emit();
    return true;
}

namespace
{
    /// The tolerance the melee band's own movement carries when a bot closes in
    /// (`MoveChase`'s melee range is the game's, and a bot at the edge of it is
    /// still attacking): a bot in melee has to stay inside the reach plus this.
    constexpr float BOT_HAZARD_KEEP_VICTIM_TOLERANCE = 0.5f;
    /// A spot of a still boss's tank stays this far inside the boss's reach (`StillBossReach2d`).
    constexpr float BOT_STILL_BOSS_REACH_MARGIN_YD = 1.0f;
    // The path to a chosen spot may be this much longer than the straight line, and at most
    // this many spots are given a path query per tick.
    constexpr float BOT_HAZARD_SPOT_PATH_RATIO = 1.6f;
    constexpr float BOT_HAZARD_SPOT_PATH_SLACK = 3.0f;
    constexpr uint32 BOT_HAZARD_SPOT_QUERIES = 6;
    // The time a bot spends before it moves once a front arc's cast is seen: a spot whose path the bot cannot run
    // in the cast's remaining time less this is late.
    constexpr int32 BOT_HAZARD_REACTION_MS = 500;
    // A relaxed front-arc escape straight out reaches this far past the arc's clearance edge.
    constexpr float BOT_HAZARD_ARC_EXIT_YD = 1.0f;
    // How far above the bot an escape spot's floor is searched from (EscapeSpotUsable), at most.
    constexpr float BOT_HAZARD_SPOT_MAX_RISE_YD = 12.0f;
    // How long an escape spot the steering refused stays out of the pick, and how near another spot must be to count as it.
    constexpr uint32 BOT_HAZARD_BLOCKED_SPOT_MS = 10000;
    constexpr float BOT_HAZARD_BLOCKED_SPOT_YD = 1.5f;
    // For this long after a ground manoeuvre ends, the hazard it left starts a new one only
    // once the bot stands inside the effect's own radius - not at the trigger margin, which another mover
    // (the posture's chase) can cross by half a yard and back on every tick.
    constexpr uint32 BOT_HAZARD_REENTRY_HOLD_MS = 1000;
    // The group members an escape with no victim leans toward: those within this many yards of the bot.
    constexpr float BOT_HAZARD_TOWARD_GROUP_YD = 40.0f;
    // A sweep escape's spot offset per bot: this many radians and yards a step (`BotHazard::SweepQuery::SpreadRad`).
    constexpr float BOT_SWEEP_SPREAD_RAD = 0.07f;
    constexpr float BOT_SWEEP_SPREAD_YD = 3.0f;
    // The farthest an encounter walk crosses a lasting ground area on its straight way out of it rather than escaping back.
    constexpr float BOT_HAZARD_CROSS_MAX_YD = 20.0f;

    /// Whether a hazard's escape point still leaves the bot able
    /// to attack the victim it already holds.
    ///
    /// `BotHazard::Collect` reports a creature-carried periodic-trigger aura as a
    /// ground hazard of `MIN_RADIUS` (2.0) yd around the creature - and in a
    /// leveling dungeon that creature is very often the party's own pull, so the
    /// escape point is `radius + MARGIN(4) + BUFFER(6)` = 12 yd away from it.
    /// Leaving it would take the *tank* out of melee with no threat, so the
    /// whole party stops casting (`Irradiated Pillager`). But
    /// `Irradiation` is a debuff *on the tank* that ticks damage wherever the
    /// tank stands - moving does not remove it - so the mechanic must not break
    /// the fight that the debuff is part of.
    ///
    /// The rule is the fight's own geometry, not a special case:
    ///   * a bot that is *inside* melee range must stay within
    ///     `Player::GetMeleeRange(victim)` (plus the chase's own tolerance) - it
    ///     may shift aside inside the band, but it must not leave it;
    ///   * a bot that fights from range must not end up further from the victim
    ///     than it already is.
    /// A hazard whose escape fails this is *not* consumed: the caller drops it
    /// from the candidate list and asks the next one, and a bot with nothing left
    /// to avoid hands the tick back to the assist.
    ///
    /// An area trigger or a cone being cast at the bot is unaffected: a cone's
    /// escape slides *sideways* at the distance the bot already stands (so a
    /// melee bot stays in melee, a ranged bot at range), and a real ground
    /// effect under a ranged bot escapes outward without exceeding its stand-off.
    ///
    /// \a loggedSource names the hazard one refusal line has already reported, so
    /// a bot standing in a mechanic it must not leave says so once.
    /// The fight's own geometry the escape must keep (see above): the victim the bot holds, and the farthest
    /// from it a spot may be. `Has` false when the bot holds no live, attackable victim on its map.
    struct VictimHold
    {
        bool Has = false;
        Unit* Victim = nullptr;
        float Limit = 0.0f;
        bool InMelee = false;
    };

    VictimHold GetVictimHold(Player* bot)
    {
        VictimHold hold;
        Unit* victim = bot->GetVictim();
        // A tank keeps the reach of a boss that holds its ground and swings at it, whatever the tank attacks: that boss
        // does not follow it out. A boss its script moved away from its home is held nowhere: it comes back to its home,
        // where the tank waits (the tank lane's home order, `UpdateTankHomeOrder`).
        if (sBotLfgMgr->IsPartyTank(bot))
        {
            Creature* stillBoss = nullptr;
            for (Unit* const attacker : bot->getAttackers())
            {
                Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
                if (!creature || !creature->IsAlive() || creature->GetVictim() != bot || !HoldsItsGround(creature))
                    continue;
                if (!stillBoss || creature == victim)
                    stillBoss = creature;
            }
            if (stillBoss)
                victim = stillBoss;
            Creature* const victimCreature = victim ? victim->ToCreature() : nullptr;
            if (victimCreature && HoldsItsGround(victimCreature)
                && victimCreature->GetExactDist2d(victimCreature->GetHomePosition().GetPositionX(), victimCreature->GetHomePosition().GetPositionY())
                    > bot->GetMeleeRange(victimCreature))
                return hold;
        }
        if (!victim || !victim->IsAlive() || victim->GetMap() != bot->GetMap()
            || !bot->IsValidAttackTarget(victim))
            return hold;
        // A victim under the ground (a boss that submerged) has no reach to keep: the escape goes where the ground is safe.
        if (victim->GetStandState() == UNIT_STAND_STATE_SUBMERGED)
            return hold;

        float const meleeBand = bot->GetMeleeRange(victim) + BOT_HAZARD_KEEP_VICTIM_TOLERANCE;
        hold.Has = true;
        hold.Victim = victim;
        hold.InMelee = bot->IsWithinMeleeRange(victim);
        // Inside melee: the hold is the melee band and nothing wider. At range: the hold is the distance the
        // bot is already fighting at. Both are centre distances - what a spot is measured with (the melee band
        // is one already: `IsWithinMeleeRange` measures centres) - never `GetDistance`, which takes both combat
        // reaches off and so would hold a ranged bot ~3 yd closer than it stands.
        hold.Limit = hold.InMelee ? meleeBand : std::max(bot->GetExactDist2d(victim), meleeBand);
        // The tank of a boss that holds its ground and swings at it: every spot stays in the boss's own reach, wherever
        // the tank stands now, since the boss swings its ranged attack at a tank out of it.
        if (Creature* const victimCreature = victim->ToCreature(); victimCreature && sBotLfgMgr->IsPartyTank(bot)
            && victimCreature->GetVictim() == bot && HoldsItsGround(victimCreature))
            hold.Limit = StillBossReach2d(bot, victimCreature, BOT_STILL_BOSS_REACH_MARGIN_YD);
        return hold;
    }

    /// Why the spots a refused escape asked were not usable (`EscapeSpotUsable`), for the refusal line.
    struct SpotRejects
    {
        uint32 Move = 0;    // inside an un-engaged hostile's aggro radius (dungeon run)
        uint32 Path = 0;    // no complete path
        uint32 Long = 0;    // the path is much longer than the straight line
        uint32 Los = 0;     // no line of sight to the victim from the spot (ranged)
        uint32 Late = 0;    // a usable spot the bot cannot reach before the cast lands
        uint32 Liquid = 0;  // in a liquid that hurts the bot (a lava or venom surface the navmesh walks)
        // The first path rejection: the spot, its floor, the path type and where the path ended.
        bool HasPath = false;
        float PathX = 0.0f, PathY = 0.0f, PathZ = 0.0f, EndX = 0.0f, EndY = 0.0f, EndZ = 0.0f;
        uint32 PathType = 0;
    };

    /// One refusal line per refused source - `escape_too_far` with a victim, `Combat.avoid.hazard what=no_spot`
    /// without one: a bot standing in a mechanic it must not (or cannot) leave says so once per streak.
    /// \a loggedBefore holds the sources refused on the previous tick (already logged), \a refusedNow
    /// collects this tick's; a source that stops being refused and is refused again logs again.
    void LogEscapeRefused(Player* bot, BotHazard::Hazard const& hazard, VictimHold const& hold, uint32 candidates,
        uint32 safe, std::set<std::pair<ObjectGuid, uint32>> const& loggedBefore, std::set<std::pair<ObjectGuid, uint32>>& refusedNow,
        SpotRejects const& rejects, uint32 relaxedSafe)
    {
        if (!hazard.Source)
            return;

        std::pair<ObjectGuid, uint32> const key{ hazard.Source->GetGUID(), hazard.Spot };
        bool const logged = loggedBefore.contains(key) || refusedNow.contains(key);
        refusedNow.insert(key);
        if (logged)
            return;

        std::string const source = BotHazard::GetSourceName(hazard);
        std::string const spell = BotHazard::GetSpellName(hazard.SpellId);

        // No victim to keep: no geometry-safe, reachable spot was found at all.
        if (!hold.Has)
        {
            BotEvent("Combat", "avoid", "hazard").Bot(bot).Str("what", "no_spot").Str("source", source).Str("spell", spell)
                .UInt("aura_spell_id", hazard.AuraSpellId).UInt("aura_trigger_spell_id", hazard.AuraTriggerSpellId).Real("radius", hazard.Radius).UInt("candidates", candidates).UInt("safe", safe).UInt("relaxed_safe", relaxedSafe)
            .UInt("rejected_move", rejects.Move).UInt("rejected_path", rejects.Path).UInt("rejected_long", rejects.Long)
            .UInt("rejected_los", rejects.Los).UInt("rejected_late", rejects.Late)
            .UInt("rejected_liquid", rejects.Liquid).Emit();
            return;
        }

        BotEvent("Combat", "spacing", "step_back").Bot(bot).Str("what", "escape_too_far").Str("target", hold.Victim->GetName())
            .UInt("entry", hold.Victim->GetEntry()).Str("source", source).Str("spell", spell).Real("radius", hazard.Radius)
            .Real("limit_yd", hold.Limit).Bool("in_melee", hold.InMelee).Str("chosen", "refused")
            .UInt("candidates", candidates).UInt("safe", safe).UInt("relaxed_safe", relaxedSafe)
            .UInt("rejected_move", rejects.Move).UInt("rejected_path", rejects.Path).UInt("rejected_long", rejects.Long)
            .UInt("rejected_los", rejects.Los).UInt("rejected_late", rejects.Late).UInt("rejected_liquid", rejects.Liquid).Bool("point", hazard.HasPoint).Real("bot_z", bot->GetPositionZ())
            .UInt("path_type", rejects.PathType).Real("path_x", rejects.PathX).Real("path_y", rejects.PathY).Real("path_z", rejects.PathZ)
            .Real("path_end_x", rejects.EndX).Real("path_end_y", rejects.EndY).Real("path_end_z", rejects.EndZ).Emit();
    }

    /// The floor at (x, y) for a bot standing at its own height. `UpdateAllowedPositionZ` finds none above the bot's
    /// start (`Map::GetHeight` looks a couple of yards up at most), so a spot on higher ground falls to the ADT
    /// heightmap, 0 in a dungeon. The floor searched from as high as a walkable slope can rise over the distance is
    /// taken too, and of the two the one nearer the bot's height is the spot's floor.
    float EncounterSpotFloor(Player* bot, float x, float y)
    {
        float const botZ = bot->GetPositionZ();
        float own = botZ;
        bot->UpdateAllowedPositionZ(x, y, own);
        float const rise = std::min(std::hypot(x - bot->GetPositionX(), y - bot->GetPositionY()), BOT_HAZARD_SPOT_MAX_RISE_YD);
        float high = botZ + rise;
        bot->UpdateAllowedPositionZ(x, y, high);
        return std::fabs(high - botZ) < std::fabs(own - botZ) ? high : own;
    }

    /// The world's say on a geometry-safe spot: a walkable path of sane length, and for a
    /// bot fighting at range a line of sight to its victim from there. `z` receives the spot's floor. In a
    /// dungeon run, a spot inside an un-engaged hostile's aggro radius is no spot (`BotDungeonMgr::MemberMoveAllowed`,
    /// kind `hazard`): with the tank fighting the Shadowy Attendants at their spawn, its dodges out of a Haunted
    /// Servitor's ground effect and a Rain of Fire walked it 14-16 yd from Baron Silverlaine and pulled him.
    bool EscapeSpotUsable(Player* bot, VictimHold const& hold, float x, float y, float& z, SpotRejects* rejects = nullptr,
        float* pathYd = nullptr)
    {
        // The floor is searched downward from the bot's height (`Map::GetHeight` ignores terrain more than a couple of
        // yards above the start), so a spot up a slope resolves to whatever lies below the terrain there - a cave floor
        // 30 yd down beside the Grizzled Warbringer camp in the Den of Nalorakk - and its path is incomplete. A spot is
        // first asked at the floor found from as high as a walkable slope can rise over the straight distance; the floor
        // from the bot's own height is the fallback when that one has no complete path.
        float const rise = std::min(std::hypot(x - bot->GetPositionX(), y - bot->GetPositionY()), BOT_HAZARD_SPOT_MAX_RISE_YD);
        float highZ = bot->GetPositionZ() + rise;
        bot->UpdateAllowedPositionZ(x, y, highZ);
        z = bot->GetPositionZ();
        bot->UpdateAllowedPositionZ(x, y, z);
        if (std::fabs(highZ - z) > 1.0f)
        {
            PathGenerator high(bot);
            high.CalculatePath(x, y, highZ, false);
            if (!(high.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)))
                z = highZ;
        }

        if (!sBotDungeonMgr->MemberMoveAllowed(bot, x, y, z, "hazard"))
        {
            if (rejects)
                ++rejects->Move;
            return false;
        }

        // A spot in a liquid that hurts the bot is no escape: the liquid step-out takes the bot back out of it at once.
        if (!bot->IsImmuneToEnvironmentalDamage())
            if (BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(bot, x, y, z); liquid.Contact && liquid.Harmful)
            {
                if (rejects)
                    ++rejects->Liquid;
                return false;
            }

        PathGenerator path(bot);
        path.CalculatePath(x, y, z, false);
        if (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE))
        {
            if (rejects)
            {
                ++rejects->Path;
                if (!rejects->HasPath)
                {
                    rejects->HasPath = true;
                    rejects->PathX = x;
                    rejects->PathY = y;
                    rejects->PathZ = z;
                    rejects->PathType = uint32(path.GetPathType());
                    G3D::Vector3 const& end = path.GetActualEndPosition();
                    rejects->EndX = end.x;
                    rejects->EndY = end.y;
                    rejects->EndZ = end.z;
                }
            }
            return false;
        }

        float const straight = std::hypot(x - bot->GetPositionX(), y - bot->GetPositionY());
        if (path.GetPathLength() > straight * BOT_HAZARD_SPOT_PATH_RATIO + BOT_HAZARD_SPOT_PATH_SLACK)
        {
            if (rejects)
                ++rejects->Long;
            return false;
        }

        // A walk that dips into a liquid that hurts the bot (a platform's edge sloping under a venom surface) is no
        // escape either: the liquid step-out turns the bot back before it gets there, and the two take turns.
        if (!bot->IsImmuneToEnvironmentalDamage())
        {
            constexpr float LIQUID_PATH_STEP_YD = 1.0f;
            Movement::PointsArray const& points = path.GetPath();
            for (size_t i = 1; i < points.size(); ++i)
            {
                G3D::Vector3 const& from = points[i - 1];
                G3D::Vector3 const& to = points[i];
                uint32 const steps = std::max<uint32>(1, uint32((to - from).length() / LIQUID_PATH_STEP_YD));
                for (uint32 step = 1; step <= steps; ++step)
                {
                    G3D::Vector3 const at = from + (to - from) * (float(step) / float(steps));
                    if (BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(bot, at.x, at.y, at.z); liquid.Contact && liquid.Harmful)
                    {
                        if (rejects)
                            ++rejects->Liquid;
                        return false;
                    }
                }
            }
        }

        if (hold.Has && !hold.InMelee && !hold.Victim->IsWithinLOS(x, y, z))
        {
            if (rejects)
                ++rejects->Los;
            return false;
        }

        if (pathYd)
            *pathYd = path.GetPathLength();
        return true;
    }
}

bool BotAI::InBossEncounter(Player const* bot, Unit const* victim)
{
    if (Creature const* const creature = victim ? victim->ToCreature() : nullptr)
        if (creature->IsDungeonBoss() || creature->isWorldBoss())
            return true;
    InstanceScript const* const instance = bot->GetInstanceScript();
    return instance && instance->IsEncounterInProgress();
}

bool BotAI::ResolveBossArena(Player const* bot, Unit const* victim, float& x, float& y, float& radius)
{
    // The victim's row, else the row of what the party's tank fights (a healer holds no victim).
    std::vector<Unit const*> bosses{ victim };
    if (Group const* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource())
                if (member->IsInMap(bot) && sBotLfgMgr->IsPartyTank(member))
                    bosses.push_back(member->GetVictim());
    for (Unit const* boss : bosses)
    {
        Creature const* const creature = boss ? boss->ToCreature() : nullptr;
        if (!creature || !creature->IsAlive() || creature->GetMap() != bot->GetMap())
            continue;
        BotHazard::BossArenaRow const* const row = BotHazard::GetBossArena(creature->GetEntry());
        if (!row || !InBossEncounter(bot, creature))
            continue;
        if (row->HasCentre)
        {
            x = row->X;
            y = row->Y;
        }
        else
        {
            x = creature->GetHomePosition().GetPositionX();
            y = creature->GetHomePosition().GetPositionY();
        }
        radius = row->Radius;
        return true;
    }
    return false;
}

bool BotAI::CastHoldsInPlace(Player const* bot, SpellInfo const* spell)
{
    if (!bot || !spell || bot->CanCastSpellWhileMoving(spell))
        return false;

    return (spell->CalcCastTime() > 0 && spell->InterruptFlags.HasFlag(SpellInterruptFlags::Movement))
        || (spell->IsChanneled() && !spell->IsMoveAllowedChannel());
}

bool BotAI::UpdateLiquidHazard(uint32 now)
{
    // The master hazard switch (`Bot.Avoid.Hazards`), as the quest and the combat layers read it.
    if (!sConfigMgr->GetBoolDefault("Bot.Avoid.Hazards", true))
        return false;
    if (!me->IsAlive() || !me->IsInWorld() || me->IsInFlight() || me->GetVehicle() || me->GetTransport()
        || me->IsBeingTeleported() || me->IsCharmed())
    {
        _liquidActive = false;
        return false;
    }

    constexpr uint32 LIQUID_EPISODE_MAX_MS = 12000;     // an episode still in the liquid by then re-chooses its spot
    constexpr uint32 LIQUID_OUT_HOLD_MS = 1500;         // out of the liquid this long (or at the spot) ends the episode
    constexpr float LIQUID_ARRIVE_YD = 1.5f;
    constexpr uint32 LIQUID_REFUSED_LOG_MS = 5000;

    // Every tick while the unit is in a liquid (IsInWater) or an episode runs, else every LIQUID_PROBE_MS: on a lava
    // surface the core's status flips between IN_WATER and WATER_WALK, so IsInWater alone misses frames.
    constexpr uint32 LIQUID_PROBE_MS = 250;
    BotHazard::LiquidContact contact;
    bool probe = me->IsInWater() || _liquidActive;
    if (!probe && getMSTimeDiff(_liquidProbeMs, now) >= LIQUID_PROBE_MS)
    {
        _liquidProbeMs = now;
        probe = true;
    }
    bool const inLiquid = probe && BotHazard::InHarmfulLiquid(me, contact);

    if (_liquidActive)
    {
        if (!inLiquid)
        {
            if (!_liquidOutMs)
                _liquidOutMs = now ? now : 1;
            bool const arrived = me->GetExactDist2d(_liquidX, _liquidY) <= LIQUID_ARRIVE_YD;
            if (arrived || getMSTimeDiff(_liquidOutMs, now) >= LIQUID_OUT_HOLD_MS)
            {
                _liquidActive = false;
                BotEvent("Hazard", "liquid", "clear").Bot(me).UInt("liquid", _liquidEntry).UInt("spell", _liquidSpell)
                    .Str("outcome", arrived ? "arrived" : "out").UInt("ms", getMSTimeDiff(_liquidStartMs, now))
                    .Real("spot_yd", me->GetExactDist2d(_liquidX, _liquidY)).Bool("combat", me->IsInCombat())
                    .Real("hp_pct", me->GetHealthPct()).Emit();
                return false;
            }
        }
        else
            _liquidOutMs = 0;

        // At the spot and still in the liquid (the spot read dry and is not): the episode ends and a new one chooses again.
        if (inLiquid && me->GetExactDist2d(_liquidX, _liquidY) <= LIQUID_ARRIVE_YD && me->movespline->Finalized())
        {
            BotEvent("Hazard", "liquid", "clear").Bot(me).UInt("liquid", _liquidEntry).UInt("spell", _liquidSpell)
                .Str("outcome", "arrived_in_liquid").UInt("ms", getMSTimeDiff(_liquidStartMs, now))
                .Real("spot_yd", me->GetExactDist2d(_liquidX, _liquidY)).Bool("combat", me->IsInCombat())
                .Real("hp_pct", me->GetHealthPct()).Emit();
            _liquidActive = false;
        }
        else if (inLiquid && getMSTimeDiff(_liquidStartMs, now) >= LIQUID_EPISODE_MAX_MS)
        {
            BotEvent("Hazard", "liquid", "clear").Bot(me).UInt("liquid", _liquidEntry).UInt("spell", _liquidSpell)
                .Str("outcome", "timeout").UInt("ms", getMSTimeDiff(_liquidStartMs, now))
                .Real("spot_yd", me->GetExactDist2d(_liquidX, _liquidY)).Bool("combat", me->IsInCombat())
                .Real("hp_pct", me->GetHealthPct()).Emit();
            _liquidActive = false;      // a new episode below chooses a spot from where the bot is now
        }
        else
        {
            if (me->HasUnitState(UNIT_STATE_CASTING))
                me->InterruptNonMeleeSpells(false);
            BotSteer::MoveTo(me, _liquidX, _liquidY, _liquidZ, "hazard_liquid");
            return true;
        }
    }

    if (!inLiquid)
        return false;

    // Where the bot was going (its running spline's end), so a bot crossing a strip of the liquid leaves it ahead.
    G3D::Vector3 destination;
    bool const hasDestination = !me->movespline->Finalized()
        && me->GetExactDist2d(me->movespline->FinalDestination().x, me->movespline->FinalDestination().y) > 3.0f;
    if (hasDestination)
        destination = me->movespline->FinalDestination();
    // A bot crossing the liquid on its own spline to a dry end (a walk with no dry way, BotTravelMgr's liquid crossing for a
    // bot that cannot fly) is let through: a step-out would turn it back, and the walk would lead it in again. The bot
    // steps out when it stands, casts or fights in the liquid, or when its spline ends in it.
    if (hasDestination && !me->IsInCombat() && !me->HasUnitState(UNIT_STATE_CASTING)
        && !BotHazard::GetLiquidContact(me, destination.x, destination.y, destination.z).Contact)
    {
        if (_liquidCrossSpline != me->movespline->GetId())
        {
            _liquidCrossSpline = me->movespline->GetId();
            BotEvent("Hazard", "liquid", "crossing").Bot(me).UInt("liquid", contact.Entry).UInt("spell", contact.SpellId)
                .Real("level", contact.Level).Real("dst_x", destination.x).Real("dst_y", destination.y).Real("dst_z", destination.z)
                .Real("dst_yd", me->GetExactDist2d(destination.x, destination.y)).UInt("spline_id", me->movespline->GetId())
                .Real("hp_pct", me->GetHealthPct()).Emit();
        }
        return false;
    }
    BotHazard::LiquidExit const exit = BotHazard::FindLiquidExit(me, hasDestination ? &destination : nullptr);
    if (!exit.Found)
    {
        if (!_liquidRefusedMs || getMSTimeDiff(_liquidRefusedMs, now) >= LIQUID_REFUSED_LOG_MS)
        {
            _liquidRefusedMs = now ? now : 1;
            BotEvent("Hazard", "liquid", "refused").Bot(me).UInt("liquid", contact.Entry).UInt("spell", contact.SpellId)
                .Real("level", contact.Level).UInt("tried", exit.Tried).UInt("no_floor", exit.NoFloor)
                .UInt("in_liquid", exit.InLiquid).UInt("no_walk", exit.NoWalk).Bool("combat", me->IsInCombat()).Emit();
        }
        return false;
    }

    _liquidActive = true;
    _liquidStartMs = now ? now : 1;
    _liquidOutMs = 0;
    _liquidEntry = contact.Entry;
    _liquidSpell = contact.SpellId;
    _liquidX = exit.X;
    _liquidY = exit.Y;
    _liquidZ = exit.Z;
    _liquidStartX = me->GetPositionX();
    _liquidStartY = me->GetPositionY();
    _liquidStartZ = me->GetPositionZ();

    uint32 cancelled = 0;
    if (me->HasUnitState(UNIT_STATE_CASTING))
    {
        Spell const* spell = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!spell)
            spell = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        cancelled = spell ? spell->GetSpellInfo()->Id : 0u;
        me->InterruptNonMeleeSpells(false);
    }
    bool const chasing = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
    if (chasing)
        me->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);

    // The liquid spell's periodic as the core runs it on this bot (its period is the caster's - the bot's own - haste
    // scaled when the spell carries SPELL_ATTR5_SPELL_HASTE_AFFECTS_PERIODIC).
    int32 liquidPeriod = -1;
    if (contact.SpellId)
        if (Aura const* aura = me->GetAura(contact.SpellId))
            for (AuraEffect const* effect : aura->GetAuraEffects())
                if (effect && effect->IsPeriodic())
                    liquidPeriod = effect->GetPeriod();
    BotEvent("Hazard", "liquid", "step_out").Bot(me).UInt("liquid", contact.Entry).UInt("spell", contact.SpellId)
        .Real("level", contact.Level).Real("start_x", _liquidStartX).Real("start_y", _liquidStartY).Real("start_z", _liquidStartZ)
        .Real("spot_x", exit.X).Real("spot_y", exit.Y).Real("spot_z", exit.Z).Real("walk_yd", exit.Walk).UInt("tried", exit.Tried)
        .UInt("in_liquid", exit.InLiquid).UInt("no_walk", exit.NoWalk).Bool("combat", me->IsInCombat())
        .UInt("victim", me->GetVictim() ? me->GetVictim()->GetEntry() : 0u).Bool("chase_dropped", chasing)
        .UInt("cancelled_cast", cancelled).Real("hp_pct", me->GetHealthPct())
        .UInt("goal", uint32(sBotMgr->GetBotGoal(me))).Bool("toward_destination", hasDestination).Int("aura_period_ms", liquidPeriod).Real("mod_casting_speed", me->m_unitData->ModCastingSpeed)
        .Real("mod_haste", me->m_unitData->ModHaste).Emit();
    TC_LOG_INFO("bots", "Bot '{}' steps out of liquid {} (spell {}) at ({:.1f}, {:.1f}, {:.1f}) to ({:.1f}, {:.1f}, {:.1f}), walk {:.1f} yd, combat {}",
        me->GetName(), contact.Entry, contact.SpellId, _liquidStartX, _liquidStartY, _liquidStartZ, exit.X, exit.Y, exit.Z, exit.Walk,
        me->IsInCombat() ? 1 : 0);
    BotSteer::MoveTo(me, _liquidX, _liquidY, _liquidZ, "hazard_liquid");
    return true;
}

bool BotAI::UpdateBreath(uint32 now)
{
    constexpr int32 BREATH_TRIGGER_DIVISOR = 3;         // the episode opens at a third of the breath maximum left
    constexpr uint32 BREATH_EPISODE_MAX_MS = 60000;     // still under water by then: the episode re-chooses its point
    constexpr uint32 BREATH_REISSUE_MS = 1000;          // a stopped move short of the point is re-issued this often
    constexpr float BREATH_ARRIVE_YD = 1.5f;
    constexpr uint32 BREATH_REFUSED_LOG_MS = 5000;
    constexpr uint32 BREATH_HOLD_OFF_MS = 2000;         // after an "arrived" end, before the next episode opens

    MirrorTimer const& timer = me->GetMirrorTimer(MIRROR_TIMER_BREATH);
    auto const clear = [&](char const* outcome)
    {
        BotEvent("Hazard", "breath", "clear").Bot(me).Str("outcome", outcome).UInt("ms", getMSTimeDiff(_breathStartMs, now))
            .Str("how", _breathKind).Bool("surfaced", _breathSurfaced).Int("breath_ms", timer.IsActive() ? timer.GetValue() : -1)
            .Int("max_ms", timer.GetMaxValue()).Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Real("z", me->GetPositionZ())
            .Real("point_yd", me->GetExactDist(_breathX, _breathY, _breathZ)).Bool("under_water", me->IsUnderWater())
            .Bool("combat", me->IsInCombat()).Real("hp_pct", me->GetHealthPct()).Emit();
        TC_LOG_INFO("bots", "Bot '{}' breath clear: {} after {} ms at ({:.1f}, {:.1f}, {:.1f}), under water {}", me->GetName(), outcome,
            getMSTimeDiff(_breathStartMs, now), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->IsUnderWater() ? 1 : 0);
        _breathActive = false;
    };
    if (!me->IsAlive() || !me->IsInWorld() || me->IsInFlight() || me->GetVehicle() || me->GetTransport()
        || me->IsBeingTeleported() || me->IsCharmed())
    {
        if (_breathActive)
            clear("aborted");
        return false;
    }

    auto const issueMove = [&]()
    {
        _breathMoveMs = now ? now : 1;
        if (me->HasUnitState(UNIT_STATE_CASTING))
            me->InterruptNonMeleeSpells(false);
        me->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
        float mx = _breathX, my = _breathY, mz = _breathZ;
        if (!_breathStraight)
            me->GetMotionMaster()->MovePoint(0, mx, my, mz, true);
        else if (BotDoorRows::CutBotPoint(me, mx, my, mz, "breath_move") != 2)
            me->GetMotionMaster()->MovePoint(0, mx, my, mz, false);
        BotSteer::Forget(me->GetGUID());
    };

    if (_breathActive)
    {
        // The core stops the timer once it has regenerated to its maximum.
        if (!timer.IsActive())
        {
            clear("refilled");
            return false;
        }
        bool const atPoint = me->GetExactDist(_breathX, _breathY, _breathZ) <= BREATH_ARRIVE_YD;
        if (!_breathSurfaced && (!me->IsUnderWater() || atPoint) && timer.IsRegenerating())
        {
            _breathSurfaced = true;
            if (me->isMoving())
                me->StopMoving();
            BotEvent("Hazard", "breath", "surfaced").Bot(me).UInt("ms", getMSTimeDiff(_breathStartMs, now)).Str("how", _breathKind)
                .Int("breath_ms", timer.GetValue()).Int("max_ms", timer.GetMaxValue()).Real("x", me->GetPositionX())
                .Real("y", me->GetPositionY()).Real("z", me->GetPositionZ()).Real("point_yd", me->GetExactDist(_breathX, _breathY, _breathZ))
                .Bool("under_water", me->IsUnderWater()).Bool("combat", me->IsInCombat()).Emit();
        }
        if (_breathSurfaced)
        {
            // Hold at the air until the timer is full: no layer below moves the bot or casts it back down.
            if (me->HasUnitState(UNIT_STATE_CASTING))
                me->InterruptNonMeleeSpells(false);
            if (timer.IsRegenerating() || !me->IsUnderWater())
                return true;
            // Pushed back under (a knockback, a current): swim to the point again.
            _breathSurfaced = false;
        }
        if (atPoint && me->movespline->Finalized())
        {
            // At the point and the breath still drains (the point read as air and is not): the episode ends and a
            // new one chooses again from here after a short hold-off.
            clear("arrived");
            _breathHoldOffMs = now ? now : 1;
            return false;
        }
        if (getMSTimeDiff(_breathStartMs, now) >= BREATH_EPISODE_MAX_MS)
            clear("timeout");       // a new episode below chooses a point from where the bot is now
        else
        {
            if (me->movespline->Finalized() && !atPoint && getMSTimeDiff(_breathMoveMs, now) >= BREATH_REISSUE_MS)
                issueMove();
            else if (me->HasUnitState(UNIT_STATE_CASTING))
                me->InterruptNonMeleeSpells(false);
            return true;
        }
    }

    if (!timer.IsActive() || timer.IsRegenerating() || timer.IsPaused() || timer.GetMaxValue() <= 0
        || timer.GetValue() > timer.GetMaxValue() / BREATH_TRIGGER_DIVISOR)
        return false;
    if (_breathHoldOffMs && getMSTimeDiff(_breathHoldOffMs, now) < BREATH_HOLD_OFF_MS)
        return false;
    _breathHoldOffMs = 0;

    BotHazard::SafePoint const point = BotHazard::FindSafePoint(me, BotHazard::SpotHarm::Breath);
    if (!point.Found)
    {
        if (!_breathRefusedMs || getMSTimeDiff(_breathRefusedMs, now) >= BREATH_REFUSED_LOG_MS)
        {
            _breathRefusedMs = now ? now : 1;
            BotEvent("Hazard", "breath", "clear").Bot(me).Str("outcome", "no_point").UInt("ms", 0u).Int("breath_ms", timer.GetValue())
                .Int("max_ms", timer.GetMaxValue()).Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Real("z", me->GetPositionZ())
                .Real("level", point.Level).UInt("tried", point.Tried).UInt("no_floor", point.NoFloor).UInt("no_sight", point.NoSight)
                .UInt("harmful", point.Harmful).UInt("no_walk", point.NoWalk).Bool("combat", me->IsInCombat()).Emit();
        }
        return false;
    }

    _breathActive = true;
    _breathSurfaced = false;
    _breathStraight = point.Straight;
    _breathKind = point.Kind;
    _breathStartMs = now ? now : 1;
    _breathX = point.X;
    _breathY = point.Y;
    _breathZ = point.Z;
    uint32 cancelled = 0;
    if (me->HasUnitState(UNIT_STATE_CASTING))
    {
        Spell const* spell = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!spell)
            spell = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        cancelled = spell ? spell->GetSpellInfo()->Id : 0u;
    }
    BotEvent("Hazard", "breath", "start").Bot(me).Int("breath_ms", timer.GetValue()).Int("max_ms", timer.GetMaxValue())
        .UInt("map", me->GetMapId()).Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Real("z", me->GetPositionZ())
        .Real("level", point.Level).Str("how", point.Kind).Real("to_x", point.X).Real("to_y", point.Y).Real("to_z", point.Z)
        .Real("distance", me->GetExactDist(point.X, point.Y, point.Z)).UInt("tried", point.Tried)
        .UInt("goal", uint32(sBotMgr->GetBotGoal(me))).Bool("combat", me->IsInCombat()).UInt("cancelled_cast", cancelled)
        .Real("hp_pct", me->GetHealthPct()).Emit();
    TC_LOG_INFO("bots", "Bot '{}' breath low ({} of {} ms) at ({:.1f}, {:.1f}, {:.1f}), surface {:.1f}: swims {} to ({:.1f}, {:.1f}, {:.1f})",
        me->GetName(), timer.GetValue(), timer.GetMaxValue(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), point.Level,
        point.Kind, point.X, point.Y, point.Z);
    issueMove();
    return true;
}

bool BotAI::UpdateCombatHazardAvoidance()
{
    // Two gates on purpose: `Bot.Avoid.Hazards` is the quest layer's own switch
    // and stays the master one, `Bot.Avoid.CombatHazards` lets a live operator
    // (or a test's BEFORE/AFTER) turn *only* the combat half off, which is what
    // isolates this change from the pre-existing questing behaviour.
    if (!sConfigMgr->GetBoolDefault("Bot.Avoid.Hazards", true)
        || !sConfigMgr->GetBoolDefault("Bot.Avoid.CombatHazards", true))
        return false;

    if (!me->IsAlive() || !me->IsInWorld())
        return false;

    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);

    // One line per reach-row creature each time this bot starts seeing it as a hazard (first seen, or seen
    // again after a gap - a charge - or casting where it was not), so the log shows every member sees each one.
    {
        uint32 const seenNow = getMSTime();
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!hazard.ReachEntry || !hazard.Source)
                continue;
            Creature const* const creature = hazard.Source->ToCreature();
            Spell const* const cast = creature ? creature->GetCurrentSpell(CURRENT_GENERIC_SPELL) : nullptr;
            uint32 const castId = cast ? cast->GetSpellInfo()->Id : 0;
            ReachSeen& seen = _reachSeen[hazard.Source->GetGUID()];
            if (!seen.LastMs || getMSTimeDiff(seen.LastMs, seenNow) > 1000 || seen.CastId != castId)
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "reach_seen").UInt("entry", hazard.ReachEntry)
                    .Str("source_guid", hazard.Source->GetGUID().ToString()).Real("radius", hazard.Radius)
                    .UInt("casting", castId).Bool("first", !seen.LastMs).Real("yd", me->GetExactDist2d(hazard.Source))
                    .Bool("friendly", creature && creature->IsFriendlyTo(me)).Emit();
            seen.LastMs = seenNow;
            seen.CastId = castId;
        }
        if (_reachSeen.size() > 64)
            std::erase_if(_reachSeen, [seenNow](auto const& entry) { return getMSTimeDiff(entry.second.LastMs, seenNow) > 60000; });
    }

    // This tick's candidates: the hazards `Worst` can rank, plus - while a
    // manoeuvre is already under way - the one it is leaving, whose own cause ends
    // it (a front arc the caster is still holding keeps the bot out of it for the
    // whole cast, and a ground effect keeps it out while it stands inside one).
    // An area trigger the bot is not inside is no candidate, only a shape the
    // chosen spot must stay out of.
    //
    // The list is worked through in order of how deeply the bot stands in each:
    // a hazard whose escape the bot must refuse is *dropped*
    // and the next candidate asked, so the tick is not consumed by a mechanic the
    // bot cannot honour.
    std::vector<BotHazard::Hazard> candidates;
    candidates.reserve(hazards.size());
    uint32 const nowMs = getMSTime();
    // Only between episodes: inside one, its own release margin (COMBAT_RELEASE_MARGIN) decides when it ends.
    bool const reentryHold = !_hazardAvoidActive && !_hazardClearedSource.IsEmpty()
        && getMSTimeDiff(_hazardClearedMs, nowMs) < BOT_HAZARD_REENTRY_HOLD_MS;
    // A tank in a tank soak set stands in its impacts (`UpdateTankSoakOrder`): no other effect walks it off.
    bool const soakingSlam = TankSoakHeld();
    // A tank given a home order (`UpdateTankHomeOrder`) waits at the home of a boss its script holds away: a front arc
    // whose reach from its caster ends short of the home spot does not walk it off the way there.
    std::optional<BotOrder::Order> homeOrder;
    if (sBotLfgMgr->IsPartyTank(me))
        if (BotControllerRef const controller = BotControllerRef::OfObject(me))
            homeOrder = BotTankOrders::OpenOf(*controller, me->GetGUID(), BotOrder::TankRole::Home);
    for (BotHazard::Hazard const& hazard : hazards)
    {
        if (soakingSlam)
            break;
        if (homeOrder && hazard.Frontal && hazard.Source
            && hazard.Source->GetExactDist2d(homeOrder->Tank.X, homeOrder->Tank.Y) > hazard.Radius)
            continue;
        // A moving effect the manoeuvre stepped out of stays its cause while the bot is still in its way.
        if (!hazard.Source || (!hazard.Inside && !(hazard.Moving && _hazardAvoidActive && hazard.SameAs(_hazardSource, _hazardSpot))))
            continue;

        // The cloud of the target a ranged bot closes on for interference is where its casts land from.
        if (!hazard.Frontal && InterferenceCloseKeeps(hazard.Source))
            continue;

        // A scripted impact still in flight is walked out of once it is due (`BotHazard::ImpactLeadMs`), not when it is
        // announced: until then the bot casts on where it stands. One it is already leaving stays the episode's cause.
        if (ResolveCombatPosture(me) != CombatPosture::Melee && BotHazard::ImpactNotDue(me, hazard)
            && !(_hazardAvoidActive && hazard.SameAs(_hazardSource, _hazardSpot)))
            continue;

        // The ground effect a manoeuvre has just left counts again only from inside its own radius for a
        // moment (BOT_HAZARD_REENTRY_HOLD_MS): it is still a shape below, so no spot is chosen inside it.
        if (reentryHold && !hazard.Frontal && hazard.SameAs(_hazardClearedSource, _hazardClearedSpot)
            && BotHazard::GetHazardDistance(me, hazard) > hazard.Radius)
            continue;

        candidates.push_back(hazard);
    }

    // Every effect in reach is a shape the escape spot must stay out of, in the same
    // distance metric `Worst` measures: the radius plus both combat reaches is what `GetDistance` takes off.
    BotHazard::EscapeQuery query;
    query.BotX = me->GetPositionX();
    query.BotY = me->GetPositionY();
    VictimHold const hold = GetVictimHold(me);
    // An announced impact whose ground the fight leaves (`NotePendingImpactToward`): the escape goes toward its point.
    auto const towardImpact = std::find_if(candidates.begin(), candidates.end(),
        [](BotHazard::Hazard const& hazard) { return hazard.LandsAtMs != 0 && hazard.HasToward; });
    if (towardImpact != candidates.end())
    {
        query.HasToward = true;
        query.TowardImpact = true;
        query.TowardX = towardImpact->TowardX;
        query.TowardY = towardImpact->TowardY;
    }
    // An announced impact with no victim to stay near (none, or one that cannot be attacked now: a boss under the surface):
    // the escape leans toward the centre of the group members within BOT_HAZARD_TOWARD_GROUP_YD, the side the group
    // fights from.
    else if (!hold.Has && me->IsInCombat() && std::any_of(candidates.begin(), candidates.end(),
        [](BotHazard::Hazard const& hazard) { return hazard.LandsAtMs != 0; }))
        if (Group const* const group = me->GetGroup())
        {
            float sumX = 0.0f;
            float sumY = 0.0f;
            uint32 members = 0;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member != me && member->IsAlive() && member->IsInMap(me) && me->GetExactDist2d(member) <= BOT_HAZARD_TOWARD_GROUP_YD)
                    {
                        sumX += member->GetPositionX();
                        sumY += member->GetPositionY();
                        ++members;
                    }
            if (members >= 2)
            {
                query.HasToward = true;
                query.TowardX = sumX / float(members);
                query.TowardY = sumY / float(members);
            }
        }
    // A boss encounter with a `bot_boss_arena` row keeps every spot (escape, carried drop) inside it.
    query.HasArena = ResolveBossArena(me, hold.Has ? hold.Victim : nullptr, query.ArenaX, query.ArenaY, query.ArenaRadius);
    // Every 5 s in an arena: where the member stands (the run's tally reads the spread and the centre distance).
    if (query.HasArena && getMSTimeDiff(_arenaSampleMs, getMSTime()) >= 5000)
    {
        _arenaSampleMs = getMSTime();
        float nearestMember = -1.0f;
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member != me && member->IsAlive() && member->IsInMap(me))
                        if (float const yd = me->GetExactDist2d(member); nearestMember < 0.0f || yd < nearestMember)
                            nearestMember = yd;
        CombatPosture const posture = ResolveCombatPosture(me);
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "arena_sample")
            .Str("role", sBotLfgMgr->IsPartyTank(me) ? "tank" : sBotRotationMgr->IsPartyHealer(me) ? "healer" : posture == CombatPosture::Melee ? "melee" : "ranged")
            .Real("arena_yd", std::hypot(query.BotX - query.ArenaX, query.BotY - query.ArenaY)).Real("arena_radius", query.ArenaRadius)
            .Real("nearest_member_yd", nearestMember).Real("victim_yd", hold.Has ? me->GetExactDist2d(hold.Victim) : -1.0f).Emit();
    }
    if (hold.Has)
    {
        query.HasVictim = true;
        query.VictimX = hold.Victim->GetPositionX();
        query.VictimY = hold.Victim->GetPositionY();
        query.HoldLimit = hold.Limit;

        // Where `UpdateCombatPosture` keeps this bot, so the spot is not one the posture walks it straight
        // back from: the ranged / healer band's inner edge (`GetDistance` there, a centre distance here), or
        // for a melee damage dealer whose target fights someone else, the spot behind the target.
        CombatPosture const posture = ResolveCombatPosture(me);
        if (posture != CombatPosture::Melee)
        {
            float const maxRange = PostureReach(me, posture);
            if (!InBossEncounter(me, hold.Victim) || KeepsCombatBand(hold.Victim))
                query.PreferMin = maxRange * BOT_COMBAT_BAND_MIN + me->GetCombatReach() + hold.Victim->GetCombatReach();
        }
        else if (!sBotLfgMgr->IsPartyTank(me) && hold.Victim->GetVictim() && hold.Victim->GetVictim() != me
            && sConfigMgr->GetBoolDefault("Bot.Combat.MeleeBehind", true, true))
        {
            query.HasPreferArc = true;
            query.PreferBearing = hold.Victim->GetOrientation() + float(M_PI);
            query.PreferHalfArc = BOT_MELEE_BEHIND_TOLERANCE;
        }
    }
    for (BotHazard::Hazard const& hazard : hazards)
    {
        if (!hazard.Source)
            continue;

        // A ground hazard carried by the victim itself (a creature's periodic-trigger aura) is not a shape:
        // every spot that keeps a melee bot on its victim is inside it, and the victim hold already refuses to
        // leave it - as a shape it would refuse every *other* escape too, leaving the bot in the fire. A point hazard
        // the victim cast (a cast_spots spot) lands away from it and stays a shape.
        if (hold.Has && !hazard.Frontal && !hazard.HasPoint && hazard.Source == hold.Victim)
            continue;

        BotHazard::EscapeShape shape;
        BotHazard::GetCentre(hazard, shape.X, shape.Y);
        // A front arc hits a target within its radius plus the target's own combat reach of the caster's centre
        // (`WorldObjectSpellConeTargetCheck` -> `WorldObject::IsInRange2d`): the caster's reach is not counted.
        shape.Radius = hazard.Radius + me->GetCombatReach() + (hazard.HasPoint || hazard.Frontal ? 0.0f : hazard.Source->GetCombatReach());
        shape.Frontal = hazard.Frontal;
        shape.HalfAngle = hazard.HalfAngle;
        shape.Facing = hazard.Facing;
        if (hazard.HalfWidth > 0.0f)
        {
            // A line hits a target whose body reaches into it: its half width and its length grow by the bot's reach.
            shape.HalfWidth = hazard.HalfWidth + me->GetCombatReach();
            shape.Radius = hazard.Radius + me->GetCombatReach();
        }
        else if (hazard.Moving)
        {
            // A moving effect covers the ground ahead of it: a line from just behind it to where it is in
            // MOVING_PATH_HORIZON_MS, as wide as it is, so no spot is chosen in its way.
            float const width = hazard.Radius + me->GetCombatReach();
            float const ahead = std::min(hazard.MoveLeftYd, hazard.MoveSpeed * float(BotHazard::MOVING_PATH_HORIZON_MS) / 1000.0f);
            shape.X -= hazard.MoveDirX * width;
            shape.Y -= hazard.MoveDirY * width;
            shape.Frontal = true;
            shape.Facing = std::atan2(hazard.MoveDirY, hazard.MoveDirX);
            shape.HalfWidth = width;
            shape.Radius = ahead + 2.0f * width;
        }
        query.Shapes.push_back(shape);
    }

    // An encounter's no-go disk is a shape every spot stays out of.
    {
        BotEncounter::NoGo noGo;
        if (BotEncounter::ActiveNoGo(me, noGo))
        {
            BotHazard::EscapeShape shape;
            shape.X = noGo.X;
            shape.Y = noGo.Y;
            shape.Radius = noGo.Radius + me->GetCombatReach();
            query.Shapes.push_back(shape);
        }
    }

    // An aura on the bot that ends in an area spell at the bot (a `bot_hazard_spell_area` aura row) is
    // taken away from every other member before it expires; the effect shapes above are the spot's other bounds.
    BotHazard::CarriedArea carried;
    if (BotHazard::GetCarriedArea(me, carried))
    {
        if (UpdateCarriedAreaAvoidance(carried, query))
            return true;
    }
    else if (_carriedActive)
    {
        float nearest = -1.0f;
        if (Group const* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member != me && member->IsAlive() && member->IsInMap(me))
                    {
                        float const yd = me->GetExactDist2d(member);
                        if (nearest < 0.0f || yd < nearest)
                            nearest = yd;
                    }
        BotEncounter::NoGo noGo;
        bool const hasNoGo = BotEncounter::ActiveNoGo(me, noGo);
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried_end").UInt("spell_id", _carriedSpellId)
            .UInt("area_spell_id", _carriedAreaSpellId).Real("nearest_member_yd", nearest).Bool("had_spot", _carriedHasSpot)
            .Real("no_go_yd", hasNoGo ? std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y) : -1.0f).Emit();
        _carriedActive = false;
        _carriedHasSpot = false;
        _carriedMoving = false;
        _carriedAuraCast.Clear();
    }

    // A creature charging a party target (a `bot_hazard_creature_charge` row) is met on its path.
    if (UpdateChargeBlock())
        return true;

    BotHazard::Hazard const* threat = nullptr;
    float x = 0.0f;
    float y = 0.0f;
    BotHazard::EscapeKind chosenKind = BotHazard::EscapeKind::Refused;
    bool sweepUrgent = false;          // the escape is from a sweeping beam that catches the bot at its run speed
    Optional<BotHazard::Hazard> sweepHold;  // a sweep the bot escaped and holds its spot against when nothing else moves it
    uint32 chosenCandidates = 0;
    uint32 chosenSafe = 0;
    float chosenVictimYd = 0.0f;
    bool chosenKeepsPosture = true;
    bool chosenHoldRelaxed = false;
    bool chosenLate = false;
    float chosenPathYd = -1.0f;
    int32 castLeftMs = -1;
    float budgetYd = -1.0f;
    bool const bossFight = hold.Has && InBossEncounter(me, hold.Victim);
    std::set<std::pair<ObjectGuid, uint32>> refusedNow;
    std::erase_if(_hazardBlockedSpots, [nowMs](BlockedEscapeSpot const& spot) { return getMSTimeDiff(spot.Ms, nowMs) > BOT_HAZARD_BLOCKED_SPOT_MS; });
    auto const blockedSpot = [this](float spotX, float spotY)
    {
        return std::any_of(_hazardBlockedSpots.begin(), _hazardBlockedSpots.end(), [spotX, spotY](BlockedEscapeSpot const& spot)
            { return std::hypot(spot.X - spotX, spot.Y - spotY) < BOT_HAZARD_BLOCKED_SPOT_YD; });
    };

    // An encounter walk (`EncounterMoveTo`) whose end lies out of every ground area and beyond the field the bot stands in
    // crosses it once: when every hazard the bot stands in is a lasting ground area (not a line, an arc, a mover or an
    // impact still to land) and the straight way on to the walk's end leaves them all within BOT_HAZARD_CROSS_MAX_YD, the
    // walk goes on instead of an escape back the way it came, which the walk would undo on its next order.
    if (!candidates.empty() && _encounterMoveGen && _encounterMoveMs && getMSTimeDiff(_encounterMoveMs, getMSTime()) < 3000
        && me->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE) == _encounterMoveGen
        && std::all_of(candidates.begin(), candidates.end(), [](BotHazard::Hazard const& hazard)
            { return hazard.Source && hazard.Source->ToAreaTrigger() && !hazard.Frontal && !hazard.Moving && hazard.HalfWidth <= 0.0f
                && !hazard.LandsAtMs; }))
    {
        auto const inGround = [&query](float px, float py)
        {
            return std::any_of(query.Shapes.begin(), query.Shapes.end(), [px, py](BotHazard::EscapeShape const& shape)
                { return !shape.Frontal && shape.HalfWidth <= 0.0f && std::hypot(px - shape.X, py - shape.Y) <= shape.Radius; });
        };
        float const endX = _encounterMoveX;
        float const endY = _encounterMoveY;
        float const walkYd = std::hypot(endX - me->GetPositionX(), endY - me->GetPositionY());
        if (walkYd > 1.0f && !inGround(endX, endY))
        {
            float exitYd = -1.0f;
            for (float d = 0.5f; d <= std::min(walkYd, BOT_HAZARD_CROSS_MAX_YD); d += 0.5f)
                if (!inGround(me->GetPositionX() + (endX - me->GetPositionX()) * d / walkYd, me->GetPositionY() + (endY - me->GetPositionY()) * d / walkYd))
                {
                    exitYd = d;
                    break;
                }
            if (exitYd > 0.0f)
            {
                if (!_hazardCrossLogMs || getMSTimeDiff(_hazardCrossLogMs, getMSTime()) >= 1000)
                {
                    _hazardCrossLogMs = getMSTime() ? getMSTime() : 1;
                    BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cross").Str("source", BotHazard::GetSourceName(candidates.front()))
                        .UInt("spell_id", candidates.front().SpellId).Real("exit_yd", exitYd).Real("walk_yd", walkYd)
                        .Real("end_x", endX).Real("end_y", endY).Emit();
                }
                return false;
            }
        }
    }

    while (!candidates.empty())
    {
        float clearance = 0.0f;
        BotHazard::Hazard const* candidate = BotHazard::Worst(me, candidates, BotHazard::COMBAT_TRIGGER_MARGIN, clearance);

        // A manoeuvre already under way is ended by its own cause, not by the
        // bot's current position (see above): a ground effect holds it until the bot is outside radius +
        // COMBAT_RELEASE_MARGIN, between the edge it *starts* at (radius + COMBAT_TRIGGER_MARGIN) and the
        // edge a chosen spot honours (radius + COMBAT_SPOT_CLEARANCE) - so a bot on the edge cannot flicker
        // between "clear" and a new episode, and a bot that arrives a little short of its spot still ends it.
        if (!candidate && _hazardAvoidActive && !_hazardSource.IsEmpty())
        {
            for (BotHazard::Hazard const& hazard : candidates)
            {
                if (hazard.SameAs(_hazardSource, _hazardSpot)
                    && BotHazard::StillThreatens(me, hazard, BotHazard::COMBAT_RELEASE_MARGIN))
                {
                    candidate = &hazard;
                    break;
                }
            }
        }

        if (!candidate)
            break;

        ObjectGuid const source = candidate->Source->GetGUID();
        uint32 const spot = candidate->Spot;

        // The destination already ordered for this very hazard stays while it is still a spot that is out of
        // every shape and keeps the victim: the bot is walking there, and a fresh choice from each new
        // position would re-issue the path every tick.
        // The hold is the one the spot was chosen under: the bot walking towards a spot nearer its victim
        // shrinks the current hold, which would otherwise disown the spot it is walking to and pick another
        // on every tick.
        BotHazard::EscapeQuery keptQuery;
        bool keepSpot = false;
        if (_hazardAvoidActive && _hazardHasMove && _hazardSource == source && _hazardSpot == spot)
        {
            keptQuery = query;
            keptQuery.HoldLimit = std::max(query.HoldLimit, _hazardHoldLimit);
            keepSpot = BotHazard::IsEscapeSpotSafe(keptQuery, _hazardMoveX, _hazardMoveY) && !blockedSpot(_hazardMoveX, _hazardMoveY);
        }
        if (keepSpot)
        {
            threat = candidate;
            x = _hazardMoveX;
            y = _hazardMoveY;
            chosenKind = _hazardKind;
            chosenVictimYd = hold.Has ? std::hypot(x - query.VictimX, y - query.VictimY) : 0.0f;
            chosenKeepsPosture = BotHazard::KeepsEscapePosture(keptQuery, x, y);
            break;
        }

        // A sweeping beam (`BotHazard::SweepEscape`): behind it, past its end or past its reach the bot stays; ahead of it
        // the bot stays until the beam comes near, then takes the shortest walk the beam does not catch (behind its start
        // edge, past its end bearing or out of its reach), else crosses to behind it.
        if (candidate->Turn != 0.0f)
        {
            BotHazard::SweepQuery sweep;
            sweep.CasterX = candidate->Source->GetPositionX();
            sweep.CasterY = candidate->Source->GetPositionY();
            sweep.Reach = candidate->Radius + me->GetCombatReach();
            sweep.StartBearing = candidate->SweepStart;
            sweep.Turn = candidate->Turn;
            sweep.RateRad = candidate->SweepRate;
            sweep.TotalRad = candidate->SweepTotal;
            sweep.BeamHalfAngle = candidate->SweepBeamHalf;
            sweep.BeamHalfWidthYd = candidate->SweepBeamHalfWidth > 0.0f ? candidate->SweepBeamHalfWidth + me->GetCombatReach() : 0.0f;
            sweep.ProgressRad = candidate->SweepProgress;
            sweep.StartsInMs = candidate->SweepStartsInMs;
            sweep.BotX = me->GetPositionX();
            sweep.BotY = me->GetPositionY();
            sweep.SpeedYd = me->GetSpeed(MOVE_RUN);
            sweep.Clearance = BotHazard::COMBAT_SPOT_CLEARANCE;
            // Each bot its own offset (five steps by its guid), so a pack that leaves together spreads over its spots.
            uint32 const spreadStep = uint32(me->GetGUID().GetCounter() % 5);
            sweep.SpreadRad = BOT_SWEEP_SPREAD_RAD * float(spreadStep);
            sweep.SpreadYd = BOT_SWEEP_SPREAD_YD * float(int32(spreadStep % 3) - 1);
            BotHazard::SweepEscapeResult const sweepResult = BotHazard::SweepEscape(sweep);
            auto const logSweep = [&](float spotX, float spotY, bool usable)
            {
                uint32 const logNow = getMSTime();
                uint8 const place = uint8(sweepResult.Place) | (sweepResult.Waiting ? 0x10 : 0) | (sweepResult.RunSpeedClear ? 0 : 0x20)
                    | (sweepResult.NearEdge ? 0x40 : 0);
                if (_sweepLogPlace == place && _sweepLogMs && getMSTimeDiff(_sweepLogMs, logNow) < 1000)
                    return;
                _sweepLogMs = logNow ? logNow : 1;
                _sweepLogPlace = place;
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "sweep").UInt("spell_id", candidate->SpellId)
                    .Str("place", BotHazard::GetSweepPlaceName(sweepResult.Place)).Bool("waiting", sweepResult.Waiting)
                    .Bool("run_speed_clear", sweepResult.RunSpeedClear).Bool("near_edge", sweepResult.NearEdge).Real("turn", candidate->Turn)
                    .Real("progress_deg", candidate->SweepProgress * 180.0f / float(M_PI)).Real("catch_s", sweepResult.CatchSec)
                    .Real("spot_x", spotX).Real("spot_y", spotY).Bool("usable", usable).Emit();
            };
            // A bot that escaped the sweep holds where it stands while it is near its edge and no other hazard needs a walk:
            // its own walks (the melee chase round the caster, its stand spot) would take it back into the part still to be
            // swept.
            if (sweepResult.Points.empty() && sweepResult.NearEdge && _hazardAvoidActive && candidate->SameAs(_hazardSource, _hazardSpot))
                sweepHold = *candidate;
            if (sweepResult.Points.empty())
            {
                logSweep(0.0f, 0.0f, true);
                candidates.erase(std::remove_if(candidates.begin(), candidates.end(),
                    [source, spot](BotHazard::Hazard const& hazard) { return hazard.SameAs(source, spot); }),
                    candidates.end());
                continue;
            }
            VictimHold const free;
            float sweepZ = 0.0f;
            // A spot out of the ground areas, reached without crossing one, first.
            std::vector<std::pair<float, float>> sweepPoints;
            for (bool const groundClear : { true, false })
                for (std::pair<float, float> const& point : sweepResult.Points)
                    if (BotHazard::EscapeWalkOutOfGround(query, point.first, point.second) == groundClear)
                        sweepPoints.push_back(point);
            for (auto const& [spotX, spotY] : sweepPoints)
            {
                if (blockedSpot(spotX, spotY) || !EscapeSpotUsable(me, free, spotX, spotY, sweepZ))
                    continue;
                threat = candidate;
                x = spotX;
                y = spotY;
                chosenKind = BotHazard::EscapeKind::Ring;
                chosenCandidates = uint32(sweepResult.Points.size());
                chosenSafe = 0;
                chosenKeepsPosture = false;
                chosenHoldRelaxed = true;
                _hazardHoldLimit = std::numeric_limits<float>::max();
                // Caught at run speed: the bot's speed or dash spell carries it out (`UseWalkAbility` urgent).
                sweepUrgent = !sweepResult.RunSpeedClear;
                logSweep(x, y, true);
                break;
            }
            if (threat)
                break;
            logSweep(sweepResult.Points.front().first, sweepResult.Points.front().second, false);
        }

        // Today's point goes first (straight away from a ground effect, sideways out of a front arc), then
        // rings around the victim; the geometry is judged first and only then the world.
        float escapeX = 0.0f;
        float escapeY = 0.0f;
        query.HasPrimary = BotHazard::GetEscapePoint(me, *candidate, BotHazard::MARGIN, BotHazard::BUFFER, escapeX, escapeY);
        query.PrimaryKind = candidate->Frontal ? BotHazard::EscapeKind::Cone : BotHazard::EscapeKind::Straight;
        query.PrimaryX = escapeX;
        query.PrimaryY = escapeY;

        // A front arc cast by a creature that is not turning with this bot (the bot is not its victim) lands when the
        // cast ends: a spot is in time only when the bot runs its path within the cast's remaining time.
        castLeftMs = -1;
        budgetYd = -1.0f;
        if (candidate->Frontal)
            if (Unit* const caster = candidate->Source->ToUnit())
                if (caster->GetVictim() != me)
                    if (Spell const* const castSpell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                    {
                        castLeftMs = castSpell->GetTimer();
                        budgetYd = me->GetSpeed(MOVE_RUN) * float(std::max(castLeftMs - BOT_HAZARD_REACTION_MS, 0)) / 1000.0f;
                    }

        BotHazard::EscapeChoice const choice = BotHazard::ChooseEscapeSpot(query);
        SpotRejects rejects;
        uint32 relaxedSafe = 0;
        uint32 queries = 0;
        BotHazard::EscapeSpot const* picked = nullptr;
        float pickedZ = 0.0f;
        float pickedPathYd = 0.0f;
        // The first usable spot that is too far for the cast: taken when no spot is in time.
        bool hasLate = false;
        BotHazard::EscapeSpot lateSpot;
        float latePathYd = 0.0f;
        for (BotHazard::EscapeSpot const& spot : choice.Safe)
        {
            if (blockedSpot(spot.X, spot.Y))
                continue;
            if (queries++ >= BOT_HAZARD_SPOT_QUERIES)
                break;
            float spotPathYd = 0.0f;
            if (EscapeSpotUsable(me, hold, spot.X, spot.Y, pickedZ, &rejects, &spotPathYd))
            {
                if (budgetYd >= 0.0f && spotPathYd > budgetYd)
                {
                    ++rejects.Late;
                    if (!hasLate)
                    {
                        hasLate = true;
                        lateSpot = spot;
                        latePathYd = spotPathYd;
                    }
                    continue;
                }
                picked = &spot;
                pickedPathYd = spotPathYd;
                break;
            }
        }
        // No spot in time: the late in-hold spot is the choice (what a bot that cannot make it anywhere does).
        auto const takeLate = [&]() -> bool
        {
            if (threat || !hasLate)
                return false;
            threat = candidate;
            x = lateSpot.X;
            y = lateSpot.Y;
            chosenKind = lateSpot.Kind;
            chosenCandidates = choice.Candidates;
            chosenSafe = uint32(choice.Safe.size());
            chosenVictimYd = lateSpot.VictimYd;
            chosenKeepsPosture = lateSpot.KeepsPosture;
            chosenLate = true;
            chosenPathYd = latePathYd;
            _hazardHoldLimit = query.HoldLimit;
            return true;
        };

        if (picked)
        {
            threat = candidate;
            x = picked->X;
            y = picked->Y;
            chosenKind = picked->Kind;
            chosenCandidates = choice.Candidates;
            chosenSafe = uint32(choice.Safe.size());
            chosenVictimYd = picked->VictimYd;
            chosenKeepsPosture = picked->KeepsPosture;
            chosenPathYd = pickedPathYd;
            _hazardHoldLimit = query.HoldLimit;
            break;
        }

        // A hazard a data row names (a creature reach row, a spell-area cast row), and every hazard during a
        // boss encounter (`InBossEncounter`), is a mechanic the fight expects the bot to walk out of, not one it fights
        // inside of: when no spot keeps the victim hold, a ranged bot (or a healer) may go out to its own casting reach
        // of the victim, and a melee bot - the tank included, whose victim follows it - may leave melee. Any other
        // hazard keeps the victim hold.
        if ((candidate->IsDataRow() || bossFight) && hold.Has)
        {
            CombatPosture const posture = ResolveCombatPosture(me);
            BotHazard::EscapeQuery relaxed = query;
            VictimHold relaxedHold = hold;
            // The tank of a boss that holds its ground keeps its melee reach: the boss does not follow it out and
            // swings its ranged attack at it there.
            Creature* const heldBoss = hold.Victim ? hold.Victim->ToCreature() : nullptr;
            bool const keepsStillBoss = posture == CombatPosture::Melee && heldBoss && heldBoss->GetVictim() == me
                && sBotLfgMgr->IsPartyTank(me) && HoldsItsGround(heldBoss);
            if (posture == CombatPosture::Melee && !keepsStillBoss)
            {
                relaxed.HasVictim = false;
                relaxed.HasPreferArc = false;
                relaxed.PreferMin = 0.0f;
                relaxedHold.Has = false;
            }
            else if (!keepsStillBoss)
            {
                float const castRange = PostureReach(me, posture);
                relaxed.HoldLimit = std::max(hold.Limit, castRange + me->GetCombatReach() + hold.Victim->GetCombatReach());
                relaxedHold.Limit = relaxed.HoldLimit;
                relaxedHold.InMelee = false;
            }
            // A front arc that lands before the bot can walk out of its angle: the hold also reaches to just past the
            // arc's radius, and the step straight out along the caster's bearing to the bot competes with the rings.
            if (budgetYd >= 0.0f && relaxed.HasVictim && !keepsStillBoss)
            {
                float sourceX = 0.0f;
                float sourceY = 0.0f;
                BotHazard::GetCentre(*candidate, sourceX, sourceY);
                float const arcRadius = candidate->Radius + me->GetCombatReach();
                float const exitYd = arcRadius + relaxed.Clearance + BOT_HAZARD_ARC_EXIT_YD;
                float dx = query.BotX - sourceX;
                float dy = query.BotY - sourceY;
                float const distance = std::hypot(dx, dy);
                if (distance < 0.5f)
                {
                    dx = std::cos(candidate->Facing);
                    dy = std::sin(candidate->Facing);
                }
                else
                {
                    dx /= distance;
                    dy /= distance;
                }
                relaxed.HasPrimary = true;
                relaxed.PrimaryKind = BotHazard::EscapeKind::Straight;
                relaxed.PrimaryX = sourceX + dx * exitYd;
                relaxed.PrimaryY = sourceY + dy * exitYd;
                float const victimToCentre = std::hypot(sourceX - relaxed.VictimX, sourceY - relaxed.VictimY);
                relaxed.HoldLimit = std::max(relaxed.HoldLimit, victimToCentre + exitYd + 0.5f);
                relaxedHold.Limit = relaxed.HoldLimit;
            }
            // A point hazard (a cast_spots spot) lands when the cast ends: the shortest step off it wins, not a spot
            // that keeps the posture band, which can be 20 yd away and is not reached in time.
            if (candidate->HasPoint)
            {
                relaxed.PreferMin = 0.0f;
                relaxed.HasPreferArc = false;
            }

            BotHazard::EscapeChoice const relaxedChoice = BotHazard::ChooseEscapeSpot(relaxed);
            relaxedSafe = uint32(relaxedChoice.Safe.size());
            uint32 relaxedQueries = 0;
            for (BotHazard::EscapeSpot const& spot : relaxedChoice.Safe)
            {
                // A point hazard (a cast_spots spot) is a short step anywhere off the point, and the nearest ring spots
                // around a victim in a cluttered camp are often unreachable: it asks more of them.
                if (blockedSpot(spot.X, spot.Y))
                    continue;
                if (relaxedQueries++ >= BOT_HAZARD_SPOT_QUERIES * (candidate->HasPoint ? 4 : 2))
                    break;
                float spotPathYd = 0.0f;
                if (EscapeSpotUsable(me, relaxedHold, spot.X, spot.Y, pickedZ, &rejects, &spotPathYd))
                {
                    if (budgetYd >= 0.0f && spotPathYd > budgetYd)
                    {
                        ++rejects.Late;
                        continue;
                    }
                    chosenPathYd = spotPathYd;
                    threat = candidate;
                    x = spot.X;
                    y = spot.Y;
                    chosenKind = spot.Kind;
                    chosenCandidates = relaxedChoice.Candidates;
                    chosenSafe = uint32(relaxedChoice.Safe.size());
                    chosenVictimYd = std::hypot(x - query.VictimX, y - query.VictimY);
                    chosenKeepsPosture = false;
                    chosenHoldRelaxed = true;
                    // The kept-spot test below measures against this limit: a melee bot's relaxed spot has none.
                    _hazardHoldLimit = relaxed.HasVictim ? relaxed.HoldLimit : std::numeric_limits<float>::max();
                    break;
                }
            }
            if (threat)
                break;
            if (takeLate())
                break;

            // In a boss encounter a hazard with no fully safe spot is still left, to the spot with the most
            // clearance (the fewest shapes, then the shallowest depth inside them: `BotHazard::ChooseLeastBadSpots`),
            // when that is clearly better than where the bot stands. Trash keeps the refusal below.
            if (bossFight)
            {
                // The other members are no shapes: players have no collision, and members may share the least-bad
                // spot (a soak, stacked healing).
                BotHazard::EscapeQuery const& spread = relaxed;
                float const currentScore = BotHazard::ScoreSpotDepth(spread, query.BotX, query.BotY);
                uint32 leastCandidates = 0;
                std::vector<float> scores;
                std::vector<BotHazard::EscapeSpot> least = BotHazard::ChooseLeastBadSpots(spread, currentScore, leastCandidates, &scores);
                // The spot already picked stays while it is within LEAST_BAD_GAIN of the best one (no flapping between
                // two near-equal spots).
                // Any hazard's pick counts: two overlapping Echoes take turns as the worst candidate.
                if (!least.empty() && !_hazardLeastBadSource.IsEmpty() && getMSTimeDiff(_hazardLeastBadMs, getMSTime()) < 3000)
                {
                    float const keptScore = BotHazard::ScoreSpotDepth(spread, _hazardLeastBadX, _hazardLeastBadY);
                    if (keptScore <= scores.front() + BotHazard::LEAST_BAD_GAIN && keptScore < currentScore - BotHazard::LEAST_BAD_GAIN)
                    {
                        BotHazard::EscapeSpot kept = least.front();
                        kept.X = _hazardLeastBadX;
                        kept.Y = _hazardLeastBadY;
                        kept.Travel = std::hypot(kept.X - query.BotX, kept.Y - query.BotY);
                        least.insert(least.begin(), kept);
                        scores.insert(scores.begin(), keptScore);
                    }
                }
                uint32 leastQueries = 0;
                for (size_t i = 0; i < least.size(); ++i)
                {
                    if (leastQueries++ >= BOT_HAZARD_SPOT_QUERIES * 2)
                        break;
                    BotHazard::EscapeSpot const& spot = least[i];
                    if (!EscapeSpotUsable(me, relaxedHold, spot.X, spot.Y, pickedZ))
                        continue;
                    threat = candidate;
                    x = spot.X;
                    y = spot.Y;
                    chosenKind = spot.Kind;
                    chosenCandidates = leastCandidates;
                    chosenSafe = 0;
                    chosenVictimYd = std::hypot(x - query.VictimX, y - query.VictimY);
                    chosenKeepsPosture = false;
                    chosenHoldRelaxed = true;
                    _hazardHoldLimit = relaxed.HasVictim ? relaxed.HoldLimit : std::numeric_limits<float>::max();
                    bool const moved = std::hypot(_hazardLeastBadX - x, _hazardLeastBadY - y) > 1.5f;
                    _hazardLeastBadMs = getMSTime();
                    if (moved || _hazardLeastBadSource.IsEmpty())
                    {
                        _hazardLeastBadSource = candidate->Source->GetGUID();
                        _hazardLeastBadX = x;
                        _hazardLeastBadY = y;
                        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "least_bad").Str("source", BotHazard::GetSourceName(*candidate))
                            .UInt("spell_id", candidate->SpellId).UInt("reach_entry", candidate->ReachEntry)
                            .UInt("aura_spell_id", candidate->AuraSpellId).UInt("aura_trigger_spell_id", candidate->AuraTriggerSpellId).Real("radius", candidate->Radius)
                            .Real("score_now", currentScore).Real("score_spot", scores[i]).UInt("shapes", uint32(spread.Shapes.size()))
                            .UInt("candidates", leastCandidates).UInt("better", uint32(least.size())).Real("spot_x", x).Real("spot_y", y)
                            .Real("travel_yd", spot.Travel).Real("victim_yd", chosenVictimYd).Emit();
                    }
                    break;
                }
                if (threat)
                    break;
            }
        }

        if (takeLate())
            break;

        // This one cannot be left: drop it and ask the next candidate.
        LogEscapeRefused(me, *candidate, hold, choice.Candidates, uint32(choice.Safe.size()), _hazardRefusedLogged, refusedNow,
            rejects, relaxedSafe);
        candidates.erase(std::remove_if(candidates.begin(), candidates.end(),
            [source, spot](BotHazard::Hazard const& hazard) { return hazard.SameAs(source, spot); }),
            candidates.end());
    }

    _hazardRefusedLogged = std::move(refusedNow);

    // No other hazard moves the bot: one that escaped a sweep holds where it stands near the sweep's edge.
    if (!threat && sweepHold)
    {
        threat = &*sweepHold;
        x = me->GetPositionX();
        y = me->GetPositionY();
        chosenKind = BotHazard::EscapeKind::Ring;
        chosenCandidates = 0;
        chosenSafe = 0;
        chosenKeepsPosture = false;
        chosenHoldRelaxed = true;
        _hazardHoldLimit = std::numeric_limits<float>::max();
    }

    if (!threat)
    {
        if (_hazardAvoidActive)
        {
            _hazardAvoidActive = false;
            _hazardClearedSource = _hazardSource;
            _hazardClearedSpot = _hazardSpot;
            _hazardClearedMs = nowMs;
            _hazardSource.Clear();
            _hazardSpot = 0;
            _hazardHasMove = false;
            _hazardArrived = false;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "clear").Emit();
        }
        return false;
    }

    _hazardKind = chosenKind;

    // A *different* hazard starts a new episode even while the old one is still
    // up: the log names what the bot is actually leaving, not the first thing it
    // ever left.
    if (!_hazardAvoidActive || !threat->SameAs(_hazardSource, _hazardSpot))
    {
        _hazardAvoidActive = true;
        _hazardSource = threat->Source->GetGUID();
        _hazardSpot = threat->Spot;
        _hazardClearedSource.Clear();
        _hazardClearedSpot = 0;
        _hazardHasMove = false;
        _hazardArrived = false;

        std::string const source = BotHazard::GetSourceName(*threat);
        std::string const spell = BotHazard::GetSpellName(threat->SpellId);
        float threatX = 0.0f;
        float threatY = 0.0f;
        BotHazard::GetCentre(*threat, threatX, threatY);
        if (threat->Frontal)
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "front_arc").Str("source", source).Str("spell", spell)
                .Real("arc_deg", threat->HalfAngle * 2.0f * (180.0f / float(M_PI))).Real("radius", threat->Radius)
                .Str("chosen", BotHazard::GetEscapeKindName(chosenKind)).UInt("candidates", chosenCandidates).UInt("safe", chosenSafe)
                .Real("spot_x", x).Real("spot_y", y).Real("victim_yd", chosenVictimYd).Real("limit_yd", hold.Has ? hold.Limit : 0.0f)
                .Bool("keeps_posture", chosenKeepsPosture).Bool("hold_relaxed", chosenHoldRelaxed).Bool("late", chosenLate)
                .Int("cast_left_ms", castLeftMs).Real("path_yd", chosenPathYd).Real("budget_yd", budgetYd).Emit();
        else
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "ground").Str("source", source).Str("spell", spell)
                .UInt("spell_id", threat->SpellId).UInt("trigger_spell_id", threat->TriggerSpellId).UInt("reach_entry", threat->ReachEntry)
                .UInt("aura_spell_id", threat->AuraSpellId).UInt("aura_trigger_spell_id", threat->AuraTriggerSpellId)
                .Real("radius", threat->Radius).Bool("point", threat->HasPoint).Real("hazard_x", threatX).Real("hazard_y", threatY)
                .Real("hazard_yd", BotHazard::GetHazardDistance(me, *threat))
                .Str("chosen", BotHazard::GetEscapeKindName(chosenKind)).UInt("candidates", chosenCandidates).UInt("safe", chosenSafe)
                .Real("spot_x", x).Real("spot_y", y).Real("victim_yd", chosenVictimYd).Real("limit_yd", hold.Has ? hold.Limit : 0.0f)
                .Bool("keeps_posture", chosenKeepsPosture).Bool("hold_relaxed", chosenHoldRelaxed).Emit();
    }

    float const z = me->GetPositionZ();

    // An escape already reached is held, not re-issued. The point generator ends on arrival, so a test on the
    // running generator alone re-issued the leg at the bot's own position on every tick for as long as the threat stayed
    // picked. A spot within the arrival radius of the previous order is the same order (the spot jitters between
    // updates); a bot within the arrival radius of the spot (2D; the escape spot carries no z of its own) has arrived
    // and stands. The held spot stays only while IsEscapeSpotSafe passes above; an unsafe one is replaced by a new pick
    // and moved to.
    constexpr float HAZARD_SPOT_ARRIVED_YD = 1.5f;
    bool const sameSpot = _hazardHasMove
        && std::hypot(_hazardMoveX - x, _hazardMoveY - y) < HAZARD_SPOT_ARRIVED_YD;
    bool const inFlight = sameSpot
        && me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
    bool const arrivedAtSpot = BotTravelMgr::InReach(me, x, y, z, HAZARD_SPOT_ARRIVED_YD);

    // A cast that holds the bot in place (PointMovementGenerator.cpp:66/:153 refuse to launch
    // the spline while Unit::IsMovementPreventedByCasting, Unit.cpp:3376) keeps it standing in
    // the hazard until the cast ends. Per blocking spell: let it finish when it is about to land
    // or when it kills the hazard's own source (the escape point still goes out below; the
    // generator waits INTERRUPTED and launches the tick the cast ends), otherwise interrupt only
    // that slot - move-allowed casts and auto-repeat shots are left alone.
    // A bot already standing on its spot moves nowhere, so its cast is not in the way.
    if (!arrivedAtSpot && me->IsMovementPreventedByCasting())
    {
        constexpr int32 HAZARD_CAST_GRACE_MS = 500;
        constexpr float HAZARD_SOURCE_LOW_HP_PCT = 20.0f;

        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = me->GetCurrentSpell(slot);
            if (!spell)
                continue;

            SpellInfo const* const info = spell->GetSpellInfo();
            bool const preparing = spell->getState() == SPELL_STATE_PREPARING
                && info->InterruptFlags.HasFlag(SpellInterruptFlags::Movement);
            bool const blocks = !me->CanCastSpellWhileMoving(info)
                && (preparing || (slot == CURRENT_CHANNELED_SPELL
                    && spell->getState() == SPELL_STATE_CHANNELING && !info->IsMoveAllowedChannel()));
            if (!blocks)
                continue;

            int32 const left = spell->GetTimer();
            std::string const source = BotHazard::GetSourceName(*threat);

            char const* why = nullptr;
            float targetHp = -1.0f;
            if (left <= HAZARD_CAST_GRACE_MS)
                why = "grace";

            if (Unit* const sourceUnit = threat->Source->ToUnit())
            {
                bool const targeted = spell->m_targets.GetUnitTargetGUID() == sourceUnit->GetGUID()
                    || (slot == CURRENT_CHANNELED_SPELL && me->m_unitData->ChannelObjects.FindIndex(sourceUnit->GetGUID()) >= 0);
                if (targeted)
                {
                    targetHp = sourceUnit->GetHealthPct();
                    if (!why && targetHp <= HAZARD_SOURCE_LOW_HP_PCT)
                        why = "source_low_hp";
                }
            }

            if (why)
            {
                if (_hazardCastKey != spell->m_castId)
                {
                    _hazardCastKey = spell->m_castId;
                    BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "finish_cast").UInt("spell", info->Id)
                        .Str("why", why).UInt("left_ms", uint32(std::max(left, 0))).Real("target_hp", targetHp)
                        .Str("source", source).Emit();
                }
                continue;
            }

            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cancel_cast").UInt("spell", info->Id)
                .UInt("left_ms", uint32(std::max(left, 0))).Str("source", source).Emit();
            me->InterruptSpell(slot, slot == CURRENT_CHANNELED_SPELL);
        }
    }


    _hazardArrived = arrivedAtSpot;
    if (!inFlight && !arrivedAtSpot)
    {
        _hazardHasMove = true;
        _hazardMoveX = x;
        _hazardMoveY = y;
        BotSteer::Issue issue;
        UseWalkAbility(x, y, z, sweepUrgent ? "sweep_outrun" : "hazard_escape", sweepUrgent);
        BotSteer::MoveTo(me, x, y, z, "hazard", &issue);
        // The steering found no walk there (an obstacle the path does not see): the next tick picks another spot.
        if (issue.Blocked)
        {
            _hazardBlockedSpots.push_back({ x, y, nowMs });
            _hazardHasMove = false;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "spot_blocked").Real("spot_x", x).Real("spot_y", y)
                .UInt("blocked", uint32(_hazardBlockedSpots.size())).Emit();
        }
    }
    else if (!sameSpot)
    {
        _hazardHasMove = true;
        _hazardMoveX = x;
        _hazardMoveY = y;
    }

    return true;
}

namespace
{
    /// One party's charge-block plan (`BotHazard::PlanChargeBlocks`), made by the first member to ask and
    /// read by the others until it is CHARGE_PLAN_TTL_MS old, so every member works from the same assignment.
    struct ChargePlan
    {
        int64 MadeMs = 0;
        std::vector<BotHazard::ChargeAssignment> Assignments;
        std::vector<BotHazard::ChargeRunner> Runners;
        std::vector<BotHazard::ChargeAssignment> Waits;   // the blockers with no runner: where they wait
        uint32 Blockers = 0;
        uint32 LoggedSignature = 0;     // the block_plan line's (listed, moving, aura, runners) last logged
    };

    /// Why the creatures of a charge row are or are not runners (the block_plan line).
    struct ChargeScan
    {
        uint32 Listed = 0;
        uint32 Moving = 0;
        uint32 Aura = 0;
        uint32 Prepared = 0;
        uint32 Waiting = 0;             // still while the summoner has the aura (not activated yet, or back home)
        // The still creatures while a charge is coming or running (prepared or waiting) and the target they charge:
        // the blockers wait between them (`BotHazard::PlanChargeWaits`).
        BotHazard::ChargeWaitQuery Wait;
        bool HasWait = false;
    };

    constexpr int64 CHARGE_PLAN_TTL_MS = 250;
    constexpr float CHARGE_SCAN_RANGE = 100.0f;
    constexpr float CHARGE_TARGET_RANGE = 150.0f;
    constexpr float CHARGE_MEMBER_RANGE = 80.0f;
    constexpr float CHARGE_HEAL_RANGE_MARGIN = 3.0f;

    std::mutex g_chargePlanLock;
    std::unordered_map<ObjectGuid, ChargePlan> g_chargePlans;   // by group

    /// The charging creatures around \a bot: a charge row's entry, moving, while its summoner carries the row's aura.
    std::vector<BotHazard::ChargeRunner> CollectChargeRunners(Player* bot, ChargeScan& scan)
    {
        std::vector<BotHazard::ChargeRunner> runners;
        std::list<Creature*> creatures;
        for (uint32 const entry : BotHazard::GetCreatureChargeEntries())
            bot->GetCreatureListWithEntryInGrid(creatures, entry, CHARGE_SCAN_RANGE);
        for (Creature* creature : creatures)
        {
            BotHazard::CreatureChargeRow const* const row = BotHazard::GetCreatureCharge(creature->GetEntry());
            if (!row || !creature->IsAlive())
                continue;
            ++scan.Listed;
            TempSummon const* const summon = creature->ToTempSummon();
            Unit const* const summoner = summon ? summon->GetSummonerUnit() : nullptr;
            if (creature->movespline->Finalized())
            {
                // Still: not a runner. While its charge is coming (the summoner's power at the row's mark, the aura not
                // yet up) or running (the aura up: the summoner activates the still ones one at a time), it is part of
                // the field the blockers wait in front of.
                if (!summoner || !summoner->IsAlive() || !summoner->IsInCombat())
                    continue;
                bool const auraUp = row->SummonerAuraId && summoner->HasAura(row->SummonerAuraId);
                if (auraUp)
                    ++scan.Waiting;
                else if (row->PreparePowerPct && summoner->GetPowerPct(summoner->GetPowerType()) >= float(row->PreparePowerPct))
                    ++scan.Prepared;
                else
                    continue;
                if (Creature const* const target = creature->FindNearestCreature(row->TargetEntry, CHARGE_TARGET_RANGE, true))
                {
                    if (!scan.HasWait)
                    {
                        scan.HasWait = true;
                        scan.Wait.Row = row;
                        scan.Wait.TargetX = target->GetPositionX();
                        scan.Wait.TargetY = target->GetPositionY();
                        scan.Wait.Reach = creature->GetCombatReach() + bot->GetCombatReach();
                    }
                    scan.Wait.Field.emplace_back(creature->GetPositionX(), creature->GetPositionY());
                    if (BotHazard::CreatureReachRow const* const reach = BotHazard::GetCreatureReach(creature->GetEntry()))
                    {
                        BotHazard::EscapeShape shape;
                        shape.X = creature->GetPositionX();
                        shape.Y = creature->GetPositionY();
                        shape.Radius = reach->Reach + creature->GetCombatReach() + bot->GetCombatReach() + BotHazard::COMBAT_SPOT_CLEARANCE;
                        scan.Wait.KeepOut.push_back(shape);
                    }
                }
                continue;
            }
            else
            {
                ++scan.Moving;
                if (row->SummonerAuraId && (!summoner || !summoner->HasAura(row->SummonerAuraId)))
                    continue;
                ++scan.Aura;
            }
            Creature const* const target = creature->FindNearestCreature(row->TargetEntry, CHARGE_TARGET_RANGE, true);
            if (!target)
                continue;
            BotHazard::ChargeRunner runner;
            runner.Guid = creature->GetGUID();
            runner.Row = row;
            runner.X = creature->GetPositionX();
            runner.Y = creature->GetPositionY();
            runner.TargetX = target->GetPositionX();
            runner.TargetY = target->GetPositionY();
            runner.Speed = creature->GetSpeed(MOVE_RUN);
            runner.Reach = creature->GetCombatReach() + bot->GetCombatReach();
            runners.push_back(runner);
        }
        return runners;
    }
}

bool BotAI::UpdateChargeBlock()
{
    constexpr float BLOCK_SPOT_ARRIVED_YD = 1.0f;
    constexpr float BLOCK_SPOT_MOVED_YD = 1.5f;
    constexpr int32 BLOCK_CAST_GRACE_MS = 300;

    auto endBlock = [this](char const* why)
    {
        if (!_blockActive)
            return;
        float chargerYd = -1.0f;
        bool chargerMoving = false;
        if (Creature const* const charger = ObjectAccessor::GetCreature(*me, _blockRunner))
        {
            chargerYd = me->GetExactDist2d(charger);
            chargerMoving = !charger->movespline->Finalized();
        }
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "block_end").Str("why", why).UInt("entry", _blockEntry)
            .UInt("target_entry", _blockTargetEntry).UInt("aura_id", _blockAuraId).Real("charger_yd", chargerYd)
            .Bool("charger_moving", chargerMoving).UInt("assignments", _blockAssignments).Emit();
        _blockActive = false;
        _blockMoving = false;
        _blockRunner.Clear();
        _blockAssignments = 0;
    };

    Group const* const group = me->GetGroup();
    if (!BotHazard::HasCreatureChargeRows() || !group || !me->IsInCombat() || sBotLfgMgr->IsPartyTank(me))
    {
        endBlock("none");
        _blockWaiting = false;
        return false;
    }

    int64 const now = GameTime::GetGameTimeMS();
    BotHazard::ChargeAssignment mine;
    bool found = false;
    uint32 runnerCount = 0;
    uint32 blockerCount = 0;
    bool waiting = false;
    BotHazard::CreatureChargeRow const* row = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_chargePlanLock);
        std::erase_if(g_chargePlans, [now](auto const& entry) { return now - entry.second.MadeMs > 5000; });
        ChargePlan& plan = g_chargePlans[group->GetGUID()];
        if (now - plan.MadeMs >= CHARGE_PLAN_TTL_MS)
        {
            plan.MadeMs = now;
            ChargeScan scan;
            plan.Runners = CollectChargeRunners(me, scan);
            plan.Assignments.clear();
            plan.Waits.clear();
            plan.Blockers = 0;
            if (!plan.Runners.empty() || scan.HasWait)
            {
                Player* tank = nullptr;
                for (GroupReference const& reference : group->GetMembers())
                    if (Player* const member = reference.GetSource())
                        if (member->IsAlive() && member->IsInMap(me) && sBotLfgMgr->IsPartyTank(member))
                            tank = member;

                std::vector<BotHazard::ChargeBlocker> blockers;
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || !member->IsAlive() || !member->IsInMap(me) || member == tank
                        || me->GetExactDist2d(member) > CHARGE_MEMBER_RANGE || !dynamic_cast<BotAI*>(member->GetAI()))
                        continue;
                    // A member taking a carried area away (a mark) is busy with it (UpdateCarriedAreaAvoidance runs first).
                    if (BotHazard::CarriedArea carried; BotHazard::GetCarriedArea(member, carried))
                        continue;
                    BotHazard::ChargeBlocker blocker;
                    blocker.Guid = member->GetGUID();
                    blocker.X = member->GetPositionX();
                    blocker.Y = member->GetPositionY();
                    blocker.Speed = member->GetSpeed(MOVE_RUN);
                    // The healer keeps the tank inside its own reach.
                    if (tank && sBotRotationMgr->IsPartyHealer(member))
                    {
                        blocker.HasAnchor = true;
                        blocker.AnchorX = tank->GetPositionX();
                        blocker.AnchorY = tank->GetPositionY();
                        blocker.AnchorRange = std::max(sBotRotationMgr->HealRange(member) - CHARGE_HEAL_RANGE_MARGIN, 5.0f);
                    }
                    float ax = 0.0f, ay = 0.0f, ar = 0.0f;
                    if (ResolveBossArena(member, member->GetVictim(), ax, ay, ar))
                    {
                        blocker.HasArena = true;
                        blocker.ArenaX = ax;
                        blocker.ArenaY = ay;
                        blocker.ArenaRadius = ar;
                    }
                    blockers.push_back(blocker);
                }
                plan.Blockers = uint32(blockers.size());
                if (!plan.Runners.empty())
                    plan.Assignments = BotHazard::PlanChargeBlocks(plan.Runners, blockers);
                // The blockers no runner takes wait close to the target, on the bearings of the still
                // creatures (the summoner activates them one at a time), out of their reach.
                if (scan.HasWait)
                {
                    std::vector<BotHazard::ChargeBlocker> free;
                    for (BotHazard::ChargeBlocker const& blocker : blockers)
                        if (std::none_of(plan.Assignments.begin(), plan.Assignments.end(),
                                [&blocker](BotHazard::ChargeAssignment const& assignment) { return assignment.Blocker == blocker.Guid; }))
                            free.push_back(blocker);
                    // A runner's own still field point is gone once it runs: its spot is the runner's start.
                    for (BotHazard::ChargeRunner const& runner : plan.Runners)
                        scan.Wait.Field.emplace_back(runner.X, runner.Y);
                    plan.Waits = BotHazard::PlanChargeWaits(scan.Wait, free);
                }
            }
            // One line each time the plan's inputs change shape (a charge starting, Echoes stopping).
            uint32 const signature = (std::min<uint32>(scan.Prepared, 255) << 24) | (std::min<uint32>(scan.Moving, 255) << 16)
                | (std::min<uint32>(scan.Aura, 255) << 8) | std::min<uint32>(uint32(plan.Assignments.size()), 15)
                | (std::min<uint32>(uint32(plan.Waits.size()), 15) << 4);
            if ((scan.Moving || scan.Prepared || scan.Waiting) && signature != plan.LoggedSignature)
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "block_plan").UInt("listed", scan.Listed)
                    .UInt("moving", scan.Moving).UInt("with_aura", scan.Aura).UInt("prepared", scan.Prepared).UInt("waiting", scan.Waiting)
                    .UInt("runners", uint32(plan.Runners.size())).UInt("blockers", plan.Blockers).UInt("assignments", uint32(plan.Assignments.size()))
                    .UInt("waits", uint32(plan.Waits.size())).Emit();
            plan.LoggedSignature = signature;
        }
        runnerCount = uint32(plan.Runners.size());
        blockerCount = plan.Blockers;
        for (BotHazard::ChargeAssignment const& assignment : plan.Assignments)
            if (assignment.Blocker == me->GetGUID())
            {
                mine = assignment;
                row = plan.Runners[assignment.RunnerIndex].Row;
                found = true;
                break;
            }
        if (!found)
            for (BotHazard::ChargeAssignment const& assignment : plan.Waits)
                if (assignment.Blocker == me->GetGUID())
                {
                    mine = assignment;
                    row = BotHazard::GetCreatureCharge(BotHazard::GetCreatureChargeEntries().front());
                    waiting = true;
                    found = true;
                    break;
                }
    }

    if (!found || !row)
    {
        endBlock(runnerCount ? "unassigned" : "no_charger");
        _blockWaiting = false;
        return false;
    }

    // A wait spot (no runner of its own: the blocker stands in front of the still creatures until one runs).
    if (waiting)
    {
        if (_blockActive)
            endBlock("wait");
        if (!_blockWaiting || std::hypot(_blockWaitX - mine.X, _blockWaitY - mine.Y) > 2.5f)
        {
            _blockWaiting = true;
            _blockWaitX = mine.X;
            _blockWaitY = mine.Y;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "block_wait").UInt("entry", row->Entry).UInt("target_entry", row->TargetEntry)
                .Real("spot_x", mine.X).Real("spot_y", mine.Y).Real("travel_yd", me->GetExactDist2d(mine.X, mine.Y)).Real("target_yd", mine.TargetYd)
                .UInt("covers", mine.Covers).UInt("blockers", blockerCount).Emit();
        }
    }
    else
        _blockWaiting = false;

    // The healer's spot also keeps its line of sight to the party's tank (the plan holds it inside the tank's reach).
    float z = me->GetPositionZ();
    me->UpdateAllowedPositionZ(mine.X, mine.Y, z);

    if (!waiting && (!_blockActive || _blockRunner != mine.Runner))
    {
        endBlock("next");
        _blockActive = true;
        _blockRunner = mine.Runner;
        _blockEntry = row->Entry;
        _blockTargetEntry = row->TargetEntry;
        _blockAuraId = row->SummonerAuraId;
        _blockHasMove = false;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "block").UInt("entry", row->Entry).UInt("target_entry", row->TargetEntry)
            .UInt("aura_id", row->SummonerAuraId).Real("spot_x", mine.X).Real("spot_y", mine.Y).Real("travel_yd", me->GetExactDist2d(mine.X, mine.Y))
            .Real("bot_sec", mine.BlockerSec).Real("charger_sec", mine.RunnerSec).Real("target_yd", mine.TargetYd).Bool("late", mine.Late).UInt("covers", mine.Covers)
            .UInt("chargers", runnerCount).UInt("blockers", blockerCount).Emit();
    }
    if (!waiting)
        ++_blockAssignments;

    bool const arrived = me->GetExactDist2d(mine.X, mine.Y) <= BLOCK_SPOT_ARRIVED_YD;
    _blockMoving = !arrived;
    if (arrived)
        return true;

    if (me->IsMovementPreventedByCasting())
        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = me->GetCurrentSpell(slot);
            if (!spell || me->CanCastSpellWhileMoving(spell->GetSpellInfo()) || spell->GetTimer() <= BLOCK_CAST_GRACE_MS)
                continue;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cancel_cast").UInt("spell", spell->GetSpellInfo()->Id)
                .UInt("left_ms", uint32(std::max(spell->GetTimer(), 0))).Str("source", "block").Emit();
            me->InterruptSpell(slot, slot == CURRENT_CHANNELED_SPELL);
        }

    // The plan moves the spot along the path as the charger runs: a new order only once it has moved.
    if (!_blockHasMove || std::hypot(_blockMoveX - mine.X, _blockMoveY - mine.Y) > BLOCK_SPOT_MOVED_YD
        || me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
    {
        _blockHasMove = true;
        _blockMoveX = mine.X;
        _blockMoveY = mine.Y;
        BotSteer::MoveTo(me, mine.X, mine.Y, z, "charge_block");
    }
    return true;
}

bool BotAI::UpdateCarriedAreaAvoidance(BotHazard::CarriedArea const& carried, BotHazard::EscapeQuery const& hazardQuery)
{
    // A tank the encounter's boss is on waits for the other tank's taunt (UpdateEncounterTankSwap) before it walks the
    // encounter's carried aura out, so the boss does not follow it; it walks anyway once 1.5 s of the aura are gone, or
    // at once when no other tank can taunt.
    if (sBotLfgMgr->IsPartyTank(me))
    {
        Creature* boss = nullptr;
        if (BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss); policy && boss
            && policy->Carried.Aura == carried.Row->TriggerSpellId && ThreatVictimOf(boss) == me && OtherTankCanTaunt(boss, 0))
            if (Aura const* const aura = me->GetAura(policy->Carried.Aura); aura && aura->GetMaxDuration() - aura->GetDuration() < 1500)
                return false;
    }

    // Past the area's radius plus a member's combat reach, this much more: members move while the aura runs.
    constexpr float CARRIED_CLEARANCE = 3.0f;
    // Kept off the aura's remaining time when sizing how far the bot can still walk (tick and path start).
    constexpr int32 CARRIED_REACTION_MS = 400;
    // Inside the healer's reach by this much.
    constexpr float CARRIED_HEAL_RANGE_MARGIN = 3.0f;
    constexpr float CARRIED_MEMBER_RANGE = 60.0f;
    constexpr float CARRIED_GATHER_RANGE = 40.0f;
    constexpr float CARRIED_AWAY_RANGE = 150.0f;

    if (!_carriedActive || _carriedAuraCast != carried.AuraCastId)
    {
        _carriedActive = true;
        _carriedAuraCast = carried.AuraCastId;
        _carriedSpellId = carried.Row->TriggerSpellId;
        _carriedAreaSpellId = carried.Row->AreaSpellId;
        _carriedHasSpot = false;
        _carriedMoving = false;
        _carriedRefusedLogged = false;
        _carriedNarrow = false;
        _carriedLeastBad = false;
        _carriedOrderId = 0;
    }

    // Where the controller places this area, the spot is its order's; the bearer picks none of its own.
    if (Optional<bool> const ordered = ExecuteCarriedOrder(carried))
    {
        if (!*ordered)
        {
            _carriedHasSpot = false;
            _carriedMoving = false;
            return false;
        }
        return MoveToCarriedSpot();
    }

    BotHazard::CarriedQuery query;
    query.Base = hazardQuery;
    query.Base.HasPrimary = false;
    query.Base.PreferMin = 0.0f;
    query.Base.HasPreferArc = false;
    query.Base.Clearance = CARRIED_CLEARANCE;
    query.Base.BotX = me->GetPositionX();
    query.Base.BotY = me->GetPositionY();

    // A ranged bot keeps its victim within its own casting reach; a melee bot (the healer's melee posture included)
    // leaves melee for the drop and keeps only the anchor below.
    VictimHold hold = GetVictimHold(me);
    CombatPosture const posture = ResolveCombatPosture(me);
    // The tank of a boss that holds its ground and swings at it keeps the boss's melee reach for the drop: the boss
    // does not follow it out and swings its ranged attack at it there.
    Creature* const heldBoss = hold.Has && hold.Victim ? hold.Victim->ToCreature() : nullptr;
    bool const keepsStillBoss = heldBoss && posture == CombatPosture::Melee && heldBoss->GetVictim() == me
        && sBotLfgMgr->IsPartyTank(me) && HoldsItsGround(heldBoss);
    if (hold.Has && posture == CombatPosture::Ranged)
    {
        query.Base.HasVictim = true;
        query.Base.VictimX = hold.Victim->GetPositionX();
        query.Base.VictimY = hold.Victim->GetPositionY();
        query.Base.HoldLimit = std::max(hold.Limit, PostureReach(me, CombatPosture::Ranged)
            + me->GetCombatReach() + hold.Victim->GetCombatReach());
        hold.InMelee = false;
    }
    else if (keepsStillBoss)
    {
        query.Base.HasVictim = true;
        query.Base.VictimX = hold.Victim->GetPositionX();
        query.Base.VictimY = hold.Victim->GetPositionY();
        query.Base.HoldLimit = hold.Limit;
    }
    else
    {
        query.Base.HasVictim = false;
        hold.Has = false;
    }

    // The creature the drop leaves behind (the row's gather_entry): when a reach row names it, the members are kept
    // out of its reach as well as out of the area (a drop that clears only the area moves them all once it lands),
    // earlier drops are kept out of the bot's own spot, and when a charge row names it the spot farthest from the
    // target it later charges ranks first (the room edge away from it). A member spacing that finds no spot falls
    // back to the area's radius alone.
    BotHazard::CreatureReachRow const* const gatherReach = carried.Row->GatherEntry ? BotHazard::GetCreatureReach(carried.Row->GatherEntry) : nullptr;
    BotHazard::CreatureChargeRow const* const gatherCharge = carried.Row->GatherEntry ? BotHazard::GetCreatureCharge(carried.Row->GatherEntry) : nullptr;
    float const memberRadius = gatherReach ? std::max(carried.Radius, gatherReach->Reach) : carried.Radius;
    size_t const baseShapes = query.Base.Shapes.size();

    Player* healer = nullptr;
    Player* tank = nullptr;
    float sumX = 0.0f;
    float sumY = 0.0f;
    uint32 members = 0;
    if (Group const* const group = me->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member == me || !member->IsAlive() || !member->IsInMap(me) || me->GetExactDist2d(member) > CARRIED_MEMBER_RANGE)
                continue;

            // Another bearer is kept clear of where it is taking its own area, not of where it stands now.
            float mx = member->GetPositionX();
            float my = member->GetPositionY();
            if (BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI()))
            {
                float sx = 0.0f;
                float sy = 0.0f;
                if (ai->GetCarriedSpot(sx, sy))
                {
                    mx = sx;
                    my = sy;
                }
            }

            BotHazard::EscapeShape shape;
            shape.X = mx;
            shape.Y = my;
            shape.Radius = memberRadius + member->GetCombatReach() + (gatherReach ? me->GetCombatReach() : 0.0f);
            query.Base.Shapes.push_back(shape);
            sumX += member->GetPositionX();
            sumY += member->GetPositionY();
            ++members;
            if (!healer && sBotRotationMgr->IsPartyHealer(member))
                healer = member;
            if (!tank && sBotLfgMgr->IsPartyTank(member))
                tank = member;
        }
    if (members)
    {
        query.HasCentroid = true;
        query.CentroidX = sumX / float(members);
        query.CentroidY = sumY / float(members);
    }

    // The drop stays inside the healer's reach; the healer itself keeps the tank in its own.
    Player* const anchor = sBotRotationMgr->IsPartyHealer(me) ? tank : healer;
    if (anchor)
    {
        query.HasAnchor = true;
        query.AnchorX = anchor->GetPositionX();
        query.AnchorY = anchor->GetPositionY();
        query.AnchorRange = std::max(sBotRotationMgr->HealRange(sBotRotationMgr->IsPartyHealer(me) ? me : anchor) - CARRIED_HEAL_RANGE_MARGIN, 5.0f);
    }

    float const speed = me->GetSpeed(MOVE_RUN);
    query.MaxTravel = std::max(1.0f, speed * float(std::max(carried.RemainingMs - CARRIED_REACTION_MS, 0)) / 1000.0f);

    // An encounter's carried aura drops far from its no-go disk (the well whose raid stands round it), on the raid's side
    // of it and clear of the ranged stand's centre, inside a healer's reach so the dispel can land there.
    {
        BotEncounter::NoGo noGo;
        if (BotEncounter::ActiveNoGo(me, noGo) && noGo.Rule->Carried.Aura == carried.Row->TriggerSpellId && noGo.Rule->Carried.MinYd > 0.0f)
        {
            query.HasMinFrom = true;
            query.MinFromX = noGo.X;
            query.MinFromY = noGo.Y;
            query.MinFromYd = noGo.Rule->Carried.MinYd;
            if (noGo.Rule->Stand.RangedYd > 0.0f)
            {
                query.HasAway = true;
                query.AwayX = noGo.X + std::cos(noGo.Rule->Stand.Bearing) * noGo.Rule->Stand.RangedYd;
                query.AwayY = noGo.Y + std::sin(noGo.Rule->Stand.Bearing) * noGo.Rule->Stand.RangedYd;
                // Half the ranged stand's yards from its centre is clear enough: past it the shorter walk wins, so the
                // drop is at the flank or the back of the ranged arc.
                query.AwayCapYd = noGo.Rule->Stand.RangedYd * 0.5f;
                // A ranged bearer does not keep its victim in reach for the walk.
                query.Base.HasVictim = false;
                hold.Has = false;
            }
        }
    }

    std::vector<BotHazard::EscapeShape> memberShapes(query.Base.Shapes.begin() + baseShapes, query.Base.Shapes.end());
    if (carried.Row->GatherEntry)
    {
        std::list<Creature*> gather;
        me->GetCreatureListWithEntryInGrid(gather, carried.Row->GatherEntry, gatherReach ? CARRIED_MEMBER_RANGE : CARRIED_GATHER_RANGE);
        for (Creature const* creature : gather)
        {
            if (!creature->IsAlive())
                continue;
            if (gatherReach)
            {
                BotHazard::EscapeShape shape;
                shape.X = creature->GetPositionX();
                shape.Y = creature->GetPositionY();
                shape.Radius = gatherReach->Reach + me->GetCombatReach() + creature->GetCombatReach();
                query.Base.Shapes.push_back(shape);
                // The drop goes on the side of the room the earlier ones are on (out of their reach), so
                // the charges come from one direction.
                query.SideX += creature->GetPositionX();
                query.SideY += creature->GetPositionY();
                ++query.SideCount;
            }
            else
                query.Gather.emplace_back(creature->GetPositionX(), creature->GetPositionY());
        }
    }
    if (query.SideCount)
    {
        query.HasSide = true;
        query.SideX /= float(query.SideCount);
        query.SideY /= float(query.SideCount);
    }
    if (gatherCharge)
        if (Creature const* const target = me->FindNearestCreature(gatherCharge->TargetEntry, CARRIED_AWAY_RANGE, true))
        {
            query.HasAway = true;
            query.AwayX = target->GetPositionX();
            query.AwayY = target->GetPositionY();
        }

    auto nearestMemberYd = [&memberShapes](float x, float y)
    {
        float nearest = -1.0f;
        for (BotHazard::EscapeShape const& shape : memberShapes)
        {
            float const yd = std::hypot(x - shape.X, y - shape.Y);
            if (nearest < 0.0f || yd < nearest)
                nearest = yd;
        }
        return nearest;
    };

    // The spot already ordered stays while it still clears everybody.
    auto narrowMembers = [&](BotHazard::CarriedQuery& narrowed)
    {
        for (size_t i = 0; i < memberShapes.size(); ++i)
            narrowed.Base.Shapes[baseShapes + i].Radius = memberShapes[i].Radius - (memberRadius - carried.Radius) - me->GetCombatReach();
    };
    bool keep = _carriedHasSpot && BotHazard::IsCarriedSpotSafe(query, _carriedX, _carriedY);
    if (!keep && _carriedHasSpot && _carriedLeastBad)
    {
        // A least-bad drop is kept while no member stands inside the area at it.
        keep = true;
        for (BotHazard::EscapeShape const& shape : memberShapes)
            if (std::hypot(_carriedX - shape.X, _carriedY - shape.Y) <= carried.Radius + 0.5f)
                keep = false;
    }
    if (!keep && _carriedHasSpot && _carriedNarrow && gatherReach)
    {
        BotHazard::CarriedQuery narrowed = query;
        narrowMembers(narrowed);
        keep = BotHazard::IsCarriedSpotSafe(narrowed, _carriedX, _carriedY);
    }
    if (!keep)
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = me->GetPositionZ();
        char const* chosen = nullptr;
        uint32 candidates = 0;
        uint32 safe = 0;
        if (BotHazard::IsCarriedSpotSafe(query, query.Base.BotX, query.Base.BotY))
        {
            x = query.Base.BotX;
            y = query.Base.BotY;
            chosen = "in_place";
        }
        else
            for (bool const narrow : { false, true })
        {
            // The second pass: the members kept out of the area's radius only.
            if (narrow)
            {
                if (!gatherReach)
                    break;
                narrowMembers(query);
            }
            BotHazard::EscapeChoice const choice = BotHazard::ChooseCarriedSpot(query);
            candidates = choice.Candidates;
            safe = uint32(choice.Safe.size());
            uint32 queries = 0;
            for (BotHazard::EscapeSpot const& spot : choice.Safe)
            {
                // The away ranking puts the room's far edge first, past which no spot is walkable; an encounter's drop far
                // from its no-go disk tries more of them.
                if (queries++ >= BOT_HAZARD_SPOT_QUERIES * (query.HasMinFrom ? 8 : 4))
                    break;
                float spotZ = 0.0f;
                if (!EscapeSpotUsable(me, hold, spot.X, spot.Y, spotZ))
                    continue;
                if (anchor && !anchor->IsWithinLOS(spot.X, spot.Y, spotZ + 2.0f))
                    continue;
                x = spot.X;
                y = spot.Y;
                z = spotZ;
                chosen = spot.Kind == BotHazard::EscapeKind::Straight ? "gather" : (narrow ? "ring_area_only" : "ring");
                _carriedNarrow = narrow;
                _carriedLeastBad = false;
                break;
            }
            if (chosen)
                break;
        }

        // In a boss encounter a drop with no fully safe spot still goes to the spot with the most clearance:
        // the fewest members inside the area (each member counts more than every other shape together), then the
        // fewest other shapes (the earlier drops' reach, the effects), then the shallowest depth, the earlier drops'
        // side as the tie-break; only a spot clearly better than where the bearer stands.
        if (!chosen && InBossEncounter(me, me->GetVictim()))
        {
            size_t const memberEnd = baseShapes + memberShapes.size();
            auto score = [&](float px, float py)
            {
                float total = 0.0f;
                for (size_t i = 0; i < query.Base.Shapes.size(); ++i)
                {
                    BotHazard::EscapeShape const& shape = query.Base.Shapes[i];
                    float const edge = shape.Radius + query.Base.Clearance;
                    float const yd = std::hypot(px - shape.X, py - shape.Y);
                    if (shape.Frontal || yd > edge)
                        continue;
                    bool const member = i >= baseShapes && i < memberEnd;
                    total += (member ? 10000.0f : 100.0f) + (edge - yd);
                }
                if (query.HasSide)
                    total += std::hypot(px - query.SideX, py - query.SideY) * 0.05f;
                return total;
            };
            float const now = score(query.Base.BotX, query.Base.BotY);
            std::vector<std::pair<float, std::pair<float, float>>> ranked;
            for (float const radius : { 3.0f, 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 24.0f })
                for (uint32 i = 0; i < BotHazard::RING_ANGLES; ++i)
                {
                    float const angle = float(2.0 * M_PI) * float(i) / float(BotHazard::RING_ANGLES);
                    float const px = query.Base.BotX + std::cos(angle) * radius;
                    float const py = query.Base.BotY + std::sin(angle) * radius;
                    ++candidates;
                    if (query.MaxTravel > 0.0f && radius > query.MaxTravel)
                        continue;
                    if (query.HasAnchor && std::hypot(px - query.AnchorX, py - query.AnchorY) > query.AnchorRange)
                        continue;
                    if (query.Base.HasArena && std::hypot(px - query.Base.ArenaX, py - query.Base.ArenaY) > query.Base.ArenaRadius)
                        continue;
                    if (query.Base.HasVictim && std::hypot(px - query.Base.VictimX, py - query.Base.VictimY) > query.Base.HoldLimit)
                        continue;
                    if (float const value = score(px, py); value < now - BotHazard::LEAST_BAD_GAIN)
                        ranked.push_back({ value + radius * 0.01f, { px, py } });
                }
            std::stable_sort(ranked.begin(), ranked.end(), [](auto const& left, auto const& right) { return left.first < right.first; });
            uint32 queries = 0;
            for (auto const& [value, spot] : ranked)
            {
                if (queries++ >= BOT_HAZARD_SPOT_QUERIES * 2)
                    break;
                float spotZ = 0.0f;
                if (!EscapeSpotUsable(me, hold, spot.first, spot.second, spotZ))
                    continue;
                if (anchor && !query.HasMinFrom && !anchor->IsWithinLOS(spot.first, spot.second, spotZ + 2.0f))
                    continue;
                x = spot.first;
                y = spot.second;
                z = spotZ;
                chosen = "least_bad";
                _carriedLeastBad = true;
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried_least_bad").UInt("spell_id", carried.Row->TriggerSpellId)
                    .Real("score_now", now).Real("score_spot", value).UInt("better", uint32(ranked.size())).Real("spot_x", x).Real("spot_y", y)
                    .Real("nearest_member_yd", nearestMemberYd(x, y)).Emit();
                break;
            }
        }

        if (!chosen)
        {
            if (!_carriedRefusedLogged)
            {
                _carriedRefusedLogged = true;
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried_no_spot").UInt("spell_id", carried.Row->TriggerSpellId)
                    .UInt("area_spell_id", carried.Row->AreaSpellId).Real("radius", carried.Radius).UInt("remaining_ms", uint32(std::max(carried.RemainingMs, 0)))
                    .UInt("candidates", candidates).UInt("safe", safe).Real("nearest_member_yd", nearestMemberYd(query.Base.BotX, query.Base.BotY))
                    .Bool("anchor", anchor != nullptr).UInt("gather", uint32(query.Gather.size())).Emit();
            }
            _carriedHasSpot = false;
            _carriedMoving = false;
            return false;
        }

        _carriedHasSpot = true;
        _carriedX = x;
        _carriedY = y;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried").UInt("spell_id", carried.Row->TriggerSpellId)
            .Str("spell", BotHazard::GetSpellName(carried.Row->TriggerSpellId)).UInt("area_spell_id", carried.Row->AreaSpellId)
            .Real("radius", carried.Radius).UInt("remaining_ms", uint32(std::max(carried.RemainingMs, 0))).Str("chosen", chosen)
            .UInt("candidates", candidates).UInt("safe", safe).Real("spot_x", x).Real("spot_y", y).Real("spot_z", z)
            .Real("travel_yd", std::hypot(x - query.Base.BotX, y - query.Base.BotY)).Real("max_travel_yd", query.MaxTravel)
            .Real("nearest_member_yd", nearestMemberYd(x, y)).Real("nearest_member_now_yd", nearestMemberYd(query.Base.BotX, query.Base.BotY))
            .Bool("anchor", anchor != nullptr).UInt("gather", uint32(query.Gather.size())).Bool("away", query.HasAway)
            .Real("away_yd", query.HasAway ? std::hypot(x - query.AwayX, y - query.AwayY) : 0.0f)
            .Bool("side", query.HasSide).Real("side_yd", query.HasSide ? std::hypot(x - query.SideX, y - query.SideY) : 0.0f)
            .UInt("kept_out", uint32(query.Base.Shapes.size() - baseShapes - memberShapes.size()))
            .Real("min_from_yd", query.HasMinFrom ? std::hypot(x - query.MinFromX, y - query.MinFromY) : -1.0f).Emit();
    }

    return MoveToCarriedSpot();
}

bool BotAI::MoveToCarriedSpot()
{
    constexpr float CARRIED_SPOT_ARRIVED_YD = 1.5f;
    constexpr int32 CARRIED_CAST_GRACE_MS = 500;

    float z = me->GetPositionZ();
    me->UpdateAllowedPositionZ(_carriedX, _carriedY, z);
    bool const arrived = BotTravelMgr::InReach(me, _carriedX, _carriedY, z, CARRIED_SPOT_ARRIVED_YD);
    _carriedMoving = !arrived;
    if (arrived)
        return true;

    // A drop_edge bearer lets a cast in progress finish and moves when it ends (the rotation starts no new cast that holds
    // in place while _carriedMoving); any other carried area cancels a cast that is not about to land (as the hazard
    // escape does).
    BotHazard::CarriedArea area;
    bool const finishCast = BotHazard::GetCarriedArea(me, area) && area.Row->DropEdge;
    if (finishCast && me->IsMovementPreventedByCasting())
    {
        if (_carriedWaitOrderId != _carriedOrderId)
        {
            _carriedWaitOrderId = _carriedOrderId;
            Spell const* const cast = me->GetCurrentSpell(CURRENT_GENERIC_SPELL) ? me->GetCurrentSpell(CURRENT_GENERIC_SPELL)
                : me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried_wait_cast").UInt("order_id", uint32(_carriedOrderId))
                .UInt("spell", cast ? cast->GetSpellInfo()->Id : 0).UInt("left_ms", cast ? uint32(std::max(cast->GetTimer(), 0)) : 0).Emit();
        }
        return true;
    }
    if (finishCast && _carriedMoveOrderId != _carriedOrderId)
    {
        _carriedMoveOrderId = _carriedOrderId;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried_move").UInt("order_id", uint32(_carriedOrderId)).Emit();
    }
    if (me->IsMovementPreventedByCasting())
        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = me->GetCurrentSpell(slot);
            if (!spell || me->CanCastSpellWhileMoving(spell->GetSpellInfo()) || spell->GetTimer() <= CARRIED_CAST_GRACE_MS)
                continue;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cancel_cast").UInt("spell", spell->GetSpellInfo()->Id)
                .UInt("left_ms", uint32(std::max(spell->GetTimer(), 0))).Str("source", "carried").Emit();
            me->InterruptSpell(slot, slot == CURRENT_CHANNELED_SPELL);
        }

    BotSteer::MoveTo(me, _carriedX, _carriedY, z, "carried_area");
    return true;
}

bool BotAI::CarriedPlacedByController(uint32 auraSpellId)
{
    BotHazard::CarriedArea carried;
    if (!BotHazard::GetCarriedArea(me, carried) || carried.Row->TriggerSpellId != auraSpellId)
        return false;
    Group const* const group = me->GetGroup();
    if (!group || !BotPositionOrders::PlansCarriedRow(*carried.Row, BotEncounter::ActivePolicy(me)))
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    return controller && controller->PositionLane().Planned(group->GetGUID());
}

Optional<bool> BotAI::ExecuteCarriedOrder(BotHazard::CarriedArea const& carried)
{
    // An area the controller has not ordered this long after the aura landed is taken away by the bearer's own choice.
    constexpr int32 CARRIED_ORDER_WAIT_MS = 1000;

    Group const* const group = me->GetGroup();
    if (!group)
        return {};
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    if (!BotPositionOrders::PlansCarriedRow(*carried.Row, policy))
        return {};
    Optional<BotOrder::Order> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return {};
        BotPositionPlan::Lane lane = controller->PositionLane();
        if (!lane.Planned(group->GetGUID()))
            return {};
        if (BotOrder::Order const* const order = lane.AreaOrderOf(me->GetGUID(), me->GetGUID(), carried.AuraCastId))
            mine = *order;
    }
    if (!mine)
    {
        Aura const* const aura = me->GetAura(carried.Row->TriggerSpellId);
        if (aura && aura->GetMaxDuration() - aura->GetDuration() > CARRIED_ORDER_WAIT_MS)
            return {};
        return false;
    }
    if (!BotOrder::IsOpen(mine->State))
        return false;

    // The executor's check while the order is unfired: held in place, or the spot out of the run's reach before the area
    // lands. A stack's bearer holds its own place.
    uint32 const now = getMSTime();
    float const spotYd = me->GetExactDist2d(mine->Position.X, mine->Position.Y);
    bool const arrived = spotYd <= std::min(1.5f, mine->Position.ToleranceYd);
    BotOrder::Reason refusal = BotOrder::Reason::None;
    if (BotOrder::IsUnfired(mine->State) && !arrived)
    {
        float const runSeconds = float(std::max<int64>(BotOrder::Diff(mine->Position.DeadlineMs, now), 0)) / 1000.0f;
        if (!me->IsAlive())
            refusal = BotOrder::Reason::Dead;
        else if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT))
            refusal = BotOrder::Reason::Stunned;
        else if (spotYd > mine->Position.ToleranceYd + me->GetSpeed(MOVE_RUN) * runSeconds)
            refusal = BotOrder::Reason::Range;
    }
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return {};
        BotOrder::Board& board = controller->OrderBoard();
        if (mine->State == BotOrder::OrderState::Issued || refusal != BotOrder::Reason::None)
            board.Ack(mine->Id, refusal, now);
        if (refusal == BotOrder::Reason::None && arrived && BotOrder::IsUnfired(mine->State))
            controller->PositionLane().Fire(mine->Id, now);
        BotOrder::EmitChanges(board, me->GetMap());
    }
    if (refusal != BotOrder::Reason::None)
        return false;

    _carriedHasSpot = true;
    _carriedX = mine->Position.X;
    _carriedY = mine->Position.Y;
    if (_carriedOrderId != mine->Id)
    {
        _carriedOrderId = mine->Id;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried").UInt("spell_id", carried.Row->TriggerSpellId)
            .Str("spell", BotHazard::GetSpellName(carried.Row->TriggerSpellId)).UInt("area_spell_id", carried.Row->AreaSpellId)
            .Real("radius", carried.Radius).UInt("remaining_ms", uint32(std::max(carried.RemainingMs, 0)))
            .Str("chosen", mine->Kind == BotOrder::OrderKind::Stack ? "order_stack" : "order_spread").Real("spot_x", _carriedX)
            .Real("spot_y", _carriedY).Real("travel_yd", spotYd).Real("nearest_member_yd", mine->Position.ClearYd)
            .UInt("order_id", mine->Id).UInt("attempt", mine->Attempt).Emit();
    }
    return true;
}

bool BotAI::UpdateEncounterStack()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterSoakStack);
    // A walk order to the stack's point is not re-issued sooner than this.
    constexpr uint32 STACK_MOVE_REPEAT_MS = 500;

    Group const* const group = me->GetGroup();
    if (!group)
        return false;
    Optional<BotOrder::Order> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return false;
        BotPositionPlan::Lane lane = controller->PositionLane();
        if (!lane.Planned(group->GetGUID()))
            return false;
        if (BotOrder::Order const* const order = lane.OpenStackOf(me->GetGUID()))
            mine = *order;
    }
    if (!mine)
        return false;

    uint32 const now = getMSTime();
    float const spotYd = me->GetExactDist2d(mine->Position.X, mine->Position.Y);
    // Inside the area with a yard to spare.
    bool const arrived = spotYd <= std::max(mine->Position.ToleranceYd - 1.0f, 1.0f);
    BotOrder::Reason refusal = BotOrder::Reason::None;
    if (BotOrder::IsUnfired(mine->State) && !arrived)
    {
        float const runSeconds = float(std::max<int64>(BotOrder::Diff(mine->Position.DeadlineMs, now), 0)) / 1000.0f;
        if (!me->IsAlive())
            refusal = BotOrder::Reason::Dead;
        else if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT))
            refusal = BotOrder::Reason::Stunned;
        else if (spotYd > mine->Position.ToleranceYd + me->GetSpeed(MOVE_RUN) * runSeconds)
            refusal = BotOrder::Reason::Range;
    }
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return false;
        BotOrder::Board& board = controller->OrderBoard();
        if (mine->State == BotOrder::OrderState::Issued || refusal != BotOrder::Reason::None)
            board.Ack(mine->Id, refusal, now);
        if (refusal == BotOrder::Reason::None && arrived && BotOrder::IsUnfired(mine->State))
            controller->PositionLane().Fire(mine->Id, now);
        BotOrder::EmitChanges(board, me->GetMap());
    }
    if (refusal != BotOrder::Reason::None || BotOrder::After(now, mine->Position.DeadlineMs))
        return false;
    if (arrived)
    {
        if (me->isMoving())
            me->StopMoving();
        return true;
    }
    if (_stackMoveMs && getMSTimeDiff(_stackMoveMs, now) < STACK_MOVE_REPEAT_MS)
        return true;
    _stackMoveMs = now ? now : 1;
    float x = mine->Position.X;
    float y = mine->Position.Y;
    float z = me->GetPositionZ();
    me->UpdateAllowedPositionZ(x, y, z);
    BotEncounter::DetourFor(me, x, y, z);
    if (UseWalkAbility(x, y, z, "stack") != 2)
        me->GetMotionMaster()->MovePoint(0, x, y, z);
    return true;
}

void BotAI::StartFollow(Unit* target, char const* why)
{
    _followTarget = target->GetGUID();
    _following = true;

    float const distance = sConfigMgr->GetFloatDefault("Bot.Follow.Distance", 2.0f);

    // A party spreads over the arc behind its anchor instead of every follower
    // walking into the one point directly behind it; the
    // group's member order gives each follower its own slot. A lone follower
    // keeps the single point, and `Bot.Follow.Distance` keeps meaning exactly
    // what it always did - the gap along the follower's own slot, not a radius.
    FollowSlot const slot = ResolveFollowSlot(me, target);
    _followSlotAngle = slot.Angle;

    // A resume to the same target is written too (at most every `BOT_FOLLOW_RESUME_RELOG_MS`): the
    // dedup key below would hide the walk back to the slot after a fight.
    if (std::strcmp(why, "resume") == 0)
    {
        uint32 const now = getMSTime();
        if (!_followResumeLogMs || getMSTimeDiff(_followResumeLogMs, now) >= BOT_FOLLOW_RESUME_RELOG_MS)
        {
            _followResumeLogMs = now ? now : 1;
            _followEventKey.clear();
        }
    }
    EmitFollow("following", target, slot.Index, slot.Followers, why);

    if (!MayMove(MoveOwner::Follow, "StartFollow"))
        return;
    if (!BotSteer::SteerBeyondHorizon(me, target, "follow"))
        me->GetMotionMaster()->MoveFollow(target, distance, ChaseAngle(slot.Angle, slot.Tolerance));
}

void BotAI::EmitFollow(char const* state, Unit const* target, uint32 slot, uint32 of, char const* why)
{
    std::string key = std::string(state) + '|' + (target ? target->GetGUID().ToString() : std::string());
    if (key == _followEventKey)
        return;
    _followEventKey = std::move(key);

    Group const* group = me->GetGroup();
    BotEvent ev("Group", "follow", "follow");
    ev.Bot(me);
    GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
    ev.Str("state", state).Str("target", target ? target->GetName() : std::string())
        .Str("target_guid", target ? target->GetGUID().ToString() : std::string())
        .UInt("slot", slot).UInt("of", of).Str("why", why).Emit();
}

void BotAI::StopFollow()
{
    if (!_following && _followTarget.IsEmpty())
        return;

    _following = false;
    _followTarget.Clear();

    EmitFollow("stopped", nullptr, 0, 0, "stop");

    if (me->HasUnitState(UNIT_STATE_FOLLOW))
    {
        me->GetMotionMaster()->Remove(FOLLOW_MOTION_TYPE);
        me->StopMoving();
    }
    // The walk to a follow stop ends with the follow (the stand or the chase that replaces it starts here).
    MotionMaster* const motion = me->GetMotionMaster();
    MovementGenerator const* const active = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    if (_stop.Move && active && static_cast<void const*>(active) == _stop.Move
        && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    _stop = FollowStop();
}

/// Move a corpse's revive point out of the camp that killed
/// it. The point is `offset` yards from the corpse, along the corpse-to-nearest-live-
/// hostile line - the reference's "human ghost-walks to the EDGE of aggro range and
/// rezzes there, mirror that". The bot is still a corpse here, so `NearTeleportTo` is
/// the only way to move it (and the only one the reference uses either) - and that
/// teleport is *finished* by `BotMgr::AcknowledgeTeleport` on the bot's own session
/// tick, so this reports the point it asked for (`outX/Y/Z`) rather than reading the
/// position back in the same tick. Returns true when the point moved.
struct ReviveSearch
{
    uint32 Tried = 0;
    uint32 NotClear = 0;
    uint32 NoFloor = 0;
    uint32 NoWalk = 0;
};

static bool ReviveAwayFromCamp(Player* me, float offset, float& outX, float& outY, float& outZ, ReviveSearch& search)
{
    struct ThreatCheck
    {
        Player* Bot;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && Bot->IsValidAttackTarget(creature);
        }
    } check{ me };

    std::vector<Unit*> nearby;
    Trinity::UnitListSearcher searcher(me->GetPhaseShift(), nearby, check);
    Cell::VisitAllObjects(me->GetPositionX(), me->GetPositionY(), me->GetMap(), searcher,
        BOT_WIPE_REVIVE_THREAT_YARDS);

    Creature* nearest = nullptr;
    float nearestDistance = 0.0f;
    for (Unit* unit : nearby)
    {
        Creature* const creature = unit->ToCreature();
        float const distance = me->GetDistance(creature);
        if (!nearest || distance < nearestDistance)
        {
            nearest = creature;
            nearestDistance = distance;
        }
    }

    if (!nearest)
        return false;

    float const corpseX = me->GetPositionX();
    float const corpseY = me->GetPositionY();
    float const corpseZ = me->GetPositionZ();

    float dx = corpseX - nearest->GetPositionX();
    float dy = corpseY - nearest->GetPositionY();
    float const length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.01f)
    {
        // The corpse and the threat share a point (an AoE that killed it in melee):
        // any direction is as good as another, and one has to be picked.
        dx = 1.0f;
        dy = 0.0f;
    }
    else
    {
        dx /= length;
        dy /= length;
    }
    float const awayAngle = std::atan2(dy, dx);

    // The live hostiles a candidate point must stand clear of: the camp around the corpse and any other camp
    // within the offset's reach (a point straight away from one camp can land in the next one - a Gilneas
    // hunter revived among the Bloodfang Stalkers 30 yd behind the Frenzied Stalkers that killed it, and
    // fought them 60 yd from its own step until the step's budget ran out).
    bool const openWorld = !me->GetMap()->Instanceable();
    std::vector<Unit*> around;
    Trinity::UnitListSearcher aroundSearcher(me->GetPhaseShift(), around, check);
    Cell::VisitAllObjects(me->GetPositionX(), me->GetPositionY(), me->GetMap(), aroundSearcher,
        openWorld ? offset * 3.0f + BOT_REVIVE_MAX_AGGRO_YD : offset + BOT_WIPE_REVIVE_THREAT_YARDS);

    // In the open world a point is clear when it stands outside the aggro radius of every hostile creature around
    // it: a point merely further from the camp than the corpse can still stand inside the next creature's reach,
    // and a point far out in a populated zone is never further than the corpse from every creature by half the
    // radius.
    auto const outsideAggro = [&around, me](float px, float py)
    {
        for (Unit* unit : around)
        {
            Creature* const creature = unit->ToCreature();
            if (!creature->IsHostileTo(me))
                continue;
            float const reach = std::min(creature->GetAttackDistance(me), BOT_REVIVE_MAX_AGGRO_YD) + BOT_REVIVE_AGGRO_MARGIN_YD;
            if (std::hypot(creature->GetPositionX() - px, creature->GetPositionY() - py) < reach)
                return false;
        }
        return true;
    };

    // The nearest live hostile's distance from a point (2D): a candidate point must stand clear of every camp,
    // not just of the one creature the bearing was taken from.
    auto const nearestHostileDistance = [&around](float px, float py)
    {
        float best = std::numeric_limits<float>::max();
        for (Unit* unit : around)
            best = std::min(best, std::hypot(unit->GetPositionX() - px, unit->GetPositionY() - py));
        return best;
    };
    float const corpseClearance = nearestHostileDistance(corpseX, corpseY);

    // One bearing straight away from the threat is not enough on a terrace or a ledge - the point
    // there falls off the edge to the floor below (the Gilneas cathedral square, 18 yd under a z 29 corpse),
    // which is no walk from the corpse, and the bot revived beside the creature that killed it. So the search
    // fans out: the full offset first on bearings turning away from straight-back (0, +-30, +-60, +-90,
    // +-120 deg), then the same bearings at shorter radii. A candidate holds when its floor is on the corpse's
    // level (searched down from just above the corpse, with the vmaps, so a cave revive stays on the cave
    // floor - from MAX_HEIGHT the search found the terrain above the cave), the bot walks to it from the corpse
    // (a pathed, complete walk no longer than 2.5x the radius) and it stands further from every live hostile
    // (within the offset's reach) than the corpse by at least half the radius - in the open world, outside every
    // hostile creature's aggro radius instead. No candidate keeps the corpse's own spot.
    static constexpr float BEARINGS_DEG[] = { 0.0f, 30.0f, -30.0f, 60.0f, -60.0f, 90.0f, -90.0f, 120.0f, -120.0f,
        150.0f, -150.0f, 180.0f };
    static constexpr float RADIUS_SHARES[] = { 1.0f, 0.66f, 0.4f, 2.0f, 3.0f };
    // A candidate's floor lies within REVIVE_MESH_VERT_YD of a navmesh polygon within REVIVE_MESH_BOX_YD of it.
    static constexpr float REVIVE_MESH_BOX_YD = 1.5f;
    static constexpr float REVIVE_MESH_VERT_YD = 2.0f;
    uint32& tried = search.Tried;
    uint32& noFloor = search.NoFloor;
    uint32& noWalk = search.NoWalk;
    uint32& notClear = search.NotClear;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    bool found = false;
    // In a dungeon run the first pass also keeps the point out of every un-engaged hostile's aggro radius
    // (`BotDungeonMgr::MemberMoveAllowed`, kind `revive`); the second is the search as it was.
    bool const gated = sBotDungeonMgr->InRunOnMap(me);
    for (int pass = gated ? 0 : 1; pass < 2 && !found; ++pass)
    for (float share : RADIUS_SHARES)
    {
        float const r = offset * share;
        if (share > 1.0f && !openWorld)
            break;
        if (r < 6.0f && share < 1.0f)
            continue;
        for (float bearingDeg : BEARINGS_DEG)
        {
            ++tried;
            float const angle = awayAngle + bearingDeg * float(M_PI) / 180.0f;
            float const cx = corpseX + std::cos(angle) * r;
            float const cy = corpseY + std::sin(angle) * r;
            if ((openWorld ? !outsideAggro(cx, cy) : nearestHostileDistance(cx, cy) < corpseClearance + r * 0.5f)
                || (pass == 0 && !sBotDungeonMgr->MemberMoveAllowed(me, cx, cy, corpseZ, "revive", 0.0f, false)))
            {
                ++notClear;
                continue;
            }
            float const height = me->GetMap()->GetHeight(me->GetPhaseShift(), cx, cy, corpseZ + 5.0f, true, 30.0f);
            if (!std::isfinite(height) || height <= INVALID_HEIGHT || std::fabs(height - corpseZ) > std::max(6.0f, r * 0.5f))
            {
                ++noFloor;
                continue;
            }
            // The floor must be one the bot stands on, on the navmesh. The probe from over the corpse reads the
            // underside of a slab as a floor (Hrdruid revived at (-11058.65, -3488.50, 69.81) under a slab of the Okril'lon
            // camp, Blasted Lands, 4.86 yd over the navmesh), and a model's top the navmesh does not cover the same way; the
            // path check below accepts either, its end lifted onto that surface.
            if (!BotSteer::HasHeadroom(me->GetMap(), me->GetPhaseShift(), cx, cy, height)
                || std::isnan(BotSteer::NavFloorZ(me->GetMap(), me->GetPhaseShift(), cx, cy, height, REVIVE_MESH_BOX_YD, REVIVE_MESH_VERT_YD)))
            {
                ++noFloor;
                continue;
            }
            // A revive point in magma or slime is a death by environmental damage on the first tick.
            {
                LiquidData liquid;
                ZLiquidStatus const liquidStatus = me->GetMap()->GetLiquidStatus(me->GetPhaseShift(), cx, cy, height, {}, &liquid,
                    me->GetCollisionHeight());
                if (liquidStatus != LIQUID_MAP_NO_WATER
                    && liquid.type_flags.HasFlag(map_liquidHeaderTypeFlags::Magma | map_liquidHeaderTypeFlags::Slime))
                {
                    ++notClear;
                    continue;
                }
            }
            // The point must be one the bot walks to from the corpse: a floor found below a terrace's edge is a
            // pocket the bot never walks out of.
            PathGenerator path(me);
            path.CalculatePath(cx, cy, height, false);
            Movement::PointsArray const& points = path.GetPath();
            float const walk = path.GetPathType() == PATHFIND_NORMAL && !points.empty() ? path.GetPathLength() : 0.0f;
            if (!walk || (points.back() - G3D::Vector3(cx, cy, height)).length() > 3.0f || walk > r * 2.5f)
            {
                ++noWalk;
                continue;
            }
            x = cx;
            y = cy;
            z = height;
            found = true;
            break;
        }
        if (found)
            break;
    }

    if (!found)
        return false;

    me->NearTeleportTo(x, y, z, me->GetOrientation());

    outX = x;
    outY = y;
    outZ = z;
    return true;
}

/// Release jitter ("instant release was a robot tell") - and
/// here it matters twice over: a wiped party whose five members stand up on the
/// same server tick is the loudest robot tell of all. Deterministic per bot (its
/// guid), so the same death reproduces.
static uint32 DungeonReleaseJitter(Player* me)
{
    uint32 const spanMs = uint32(std::max(0, sConfigMgr->GetIntDefault(
        "Bot.CorpseRecovery.ReleaseJitterMs", BOT_DUNGEON_DEATH_JITTER_SPAN_MS)));

    return spanMs
        ? BOT_DUNGEON_DEATH_JITTER_MIN_MS
            + uint32((me->GetGUID().GetCounter() * 2654435761ull) % (spanMs + 1))
        : 0;
}

bool BotAI::HandleDungeonDeath(uint32 now)
{
    if (!_dungeonDeathSinceMs)
    {
        _dungeonDeathSinceMs = now ? now : 1;

        // Release-vs-wait tree - "a corpse waits only while a
        // resurrection is actually possible". The reference's split was a class
        // list (`group_can_rez`: an alive healer-class groupmate within 80 yd of the
        // corpse is worth `Bot.CorpseRecovery.GroupRezWaitMs`, its
        // `kGroupRezWaitMs`; anybody else is worth only the
        // `Bot.CorpseRecovery.ReleaseStallMs` stall, `kPreReleaseStallMs`) - and it
        // held corpses nobody could raise for 90 s while it would *not* have waited
        // for the one resurrection a death knight brings. `ResolveRezWait` asks the
        // capability instead, through the same spellbook-by-effect scan the resurrection
        // assistant casts from.
        RezWait const rez = ResolveRezWait(me);
        uint32 const stallMs = uint32(std::max(0, sConfigMgr->GetIntDefault(
            "Bot.CorpseRecovery.ReleaseStallMs", BOT_DUNGEON_DEATH_STALL_MS)));
        uint32 const rezWaitMs = uint32(std::max(0, sConfigMgr->GetIntDefault(
            "Bot.CorpseRecovery.GroupRezWaitMs", BOT_DUNGEON_DEATH_GROUP_REZ_WAIT_MS)));
        _dungeonDeathHoldMs = (rez.Waits() ? rezWaitMs : stallMs) + DungeonReleaseJitter(me);

        // The wait names the carrier it is waiting on: which member, with which
        // spell, at what distance is the whole of the evidence for the decision.
        // Each release names the half that failed instead.
        std::string why;
        switch (rez.Reason)
        {
            case RezWait::Shape::Carrier:
                why = Trinity::StringFormat(
                    "because '{}' carries resurrection {} and stands {:.1f} yd away (Bot.CorpseRecovery.RezReachYards = {:.0f})",
                    rez.Carrier->GetName(), rez.SpellId, rez.Distance, rez.ReachYards);
                break;
            case RezWait::Shape::CarrierTooFar:
                why = Trinity::StringFormat(
                    "with no resurrection in sight: the nearest carrier '{}' (resurrection {}) stands {:.1f} yd away, past Bot.CorpseRecovery.RezReachYards = {:.0f}, and a carrier that cannot reach the corpse is not worth waiting for",
                    rez.Carrier->GetName(), rez.SpellId, rez.Distance, rez.ReachYards);
                break;
            case RezWait::Shape::OtherInstance:
                why = Trinity::StringFormat(
                    "with no resurrection in sight: its carrier '{}' (resurrection {}) stands in another instance of map {} (instance {} vs this corpse's {}), so its resurrection cannot reach this corpse however near it reads",
                    rez.Carrier->GetName(), rez.SpellId, me->GetMapId(),
                    rez.Carrier->GetMap()->GetInstanceId(), me->GetMap()->GetInstanceId());
                break;
            case RezWait::Shape::NoCarrier:
                why = Trinity::StringFormat(
                    "with no resurrection in sight: no alive party member carries a resurrection spell at all (Bot.CorpseRecovery.RezReachYards = {:.0f})",
                    rez.ReachYards);
                break;
        }

        // The hold as a row, once per rule/reason change (here, and where the wipe latches).
        char const* const rule = rez.Reason == RezWait::Shape::Carrier ? "Carrier"
            : rez.Reason == RezWait::Shape::CarrierTooFar ? "CarrierTooFar"
            : rez.Reason == RezWait::Shape::OtherInstance ? "OtherInstance" : "NoCarrier";
        auto const ctx = sBotQuestMgr->GetCombatContext(me);
        BotEvent("Combat", "death", "held").Bot(me).Span(ctx.Attempt, ctx.Trip)
            .Str("rule", rule).Str("reason", why).UInt("held_ms", now - _dungeonDeathSinceMs)
            .UInt("hold_ms", _dungeonDeathHoldMs).Emit();
    }

    // Third release condition, and the only one re-read every
    // tick: while the run is wiping, the cascade is taking the party to the
    // entrance anyway, so a corpse must not sit out the rest of its own
    // hold first - neither the 90 s a carrier had bought it nor the release stall.
    // A corpse that dies *during* an existing wipe takes this at its first tick
    // already: `UpdateAI` gives a downed bot its run's tick before the
    // corpse-recovery gate, so the latch is on before the decision above reads it.
    if (!_dungeonDeathWipeMs && sBotDungeonMgr->IsWipeRecovery(me))
    {
        _dungeonDeathWipeMs = now ? now : 1;

        // Whichever release comes first: a wipe that latches at the very end of a
        // hold must not push the corpse's release back past that hold.
        uint32 const elapsedMs = _dungeonDeathWipeMs - _dungeonDeathSinceMs;
        uint32 const leftMs = _dungeonDeathHoldMs > elapsedMs ? _dungeonDeathHoldMs - elapsedMs : 0;
        _dungeonDeathWipeHoldMs = std::min(leftMs, DungeonReleaseJitter(me));
        {
            auto const ctx = sBotQuestMgr->GetCombatContext(me);
            BotEvent("Combat", "death", "held").Bot(me).Span(ctx.Attempt, ctx.Trip)
                .Str("rule", "WipeRecovery").Str("reason", "the run this corpse is in is wiping: the cascade goes to the entrance anyway")
                .UInt("held_ms", elapsedMs).UInt("hold_ms", _dungeonDeathWipeHoldMs).UInt("own_hold_ms", _dungeonDeathHoldMs).Emit();
        }

    }

    uint32 const sinceMs = _dungeonDeathWipeMs ? _dungeonDeathWipeMs : _dungeonDeathSinceMs;
    uint32 const holdMs = _dungeonDeathWipeMs ? _dungeonDeathWipeHoldMs : _dungeonDeathHoldMs;
    if (now - sinceMs < holdMs)
        return true;

    // A boss encounter in progress in a raid holds the release until the encounter ends (the boss dies, or the raid wipes and
    // the boss resets): a player cannot zone in during an encounter, and the release puts the player back at the
    // entrance inside the instance - the same rule `WorldSession::HandleRepopRequest` applies to a human. A battle
    // resurrection still lands (the request is answered before this hold); a wipe latched meanwhile releases with
    // its short jitter once the encounter has ended.
    if (me->IsDungeonReleaseHeldByEncounter())
    {
        if (!_dungeonDeathEncounterLogged)
        {
            _dungeonDeathEncounterLogged = true;
            auto const ctx = sBotQuestMgr->GetCombatContext(me);
            BotEvent("Combat", "death", "held").Bot(me).Span(ctx.Attempt, ctx.Trip)
                .Str("rule", "EncounterInProgress").Str("reason", "a boss encounter of this instance is in progress: the corpse waits for a battle resurrection or the encounter's end")
                .UInt("held_ms", now - _dungeonDeathSinceMs).UInt("hold_ms", holdMs).Emit();
        }
        return true;
    }

    // A resurrection already being cast at this corpse outlasts the hold: releasing now would put the bot at the
    // entrance a moment before the cast lands (a carrier's out-of-combat resurrection starts only when the fight ends,
    // which can be seconds before the hold runs out).
    if (Player* const caster = ResurrectionCastAt(me))
    {
        if (_dungeonDeathRezCastLogged != caster->GetGUID())
        {
            _dungeonDeathRezCastLogged = caster->GetGUID();
            auto const ctx = sBotQuestMgr->GetCombatContext(me);
            BotEvent("Combat", "death", "held").Bot(me).Span(ctx.Attempt, ctx.Trip)
                .Str("rule", "RezCasting").Str("reason", Trinity::StringFormat("'{}' is casting a resurrection at this corpse", caster->GetName()))
                .UInt("held_ms", now - _dungeonDeathSinceMs).UInt("hold_ms", holdMs).Emit();
        }
        return true;
    }

    return !ReviveAtDungeonEntrance(now);
}

Player* BotAI::ResurrectionCastAt(Player* corpse)
{
    Group const* const group = corpse->GetGroup();
    if (!group)
        return nullptr;
    for (GroupReference const& ref : group->GetMembers())
    {
        Player* const member = ref.GetSource();
        if (!member || member == corpse || !member->IsAlive() || !member->IsInMap(corpse))
            continue;
        Spell const* const spell = member->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (!spell || spell->getState() != SPELL_STATE_PREPARING)
            continue;
        Corpse const* const corpseTarget = spell->m_targets.GetCorpseTarget();
        if (spell->m_targets.GetUnitTargetGUID() != corpse->GetGUID()
            && !(corpseTarget && corpseTarget->GetOwnerGUID() == corpse->GetGUID()))
            continue;
        if (spell->GetSpellInfo()->HasEffect(SPELL_EFFECT_RESURRECT) || spell->GetSpellInfo()->HasEffect(SPELL_EFFECT_RESURRECT_WITH_AURA))
            return member;
    }
    return nullptr;
}

void BotAI::ResetDungeonDeath()
{
    _dungeonDeathRezCastLogged.Clear();
    _dungeonDeathEncounterLogged = false;
    _dungeonDeathSinceMs = 0;
    _dungeonDeathHoldMs = 0;
    _dungeonDeathWipeMs = 0;
    _dungeonDeathWipeHoldMs = 0;
}

bool BotAI::ReviveAtDungeonEntrance(uint32 now)
{
    // Where the dungeon death puts the bot back: the dungeon's own entrance, the
    // same resolve a human's release uses (`Player::GetDungeonEntrance`: the
    // dungeon finder run's port-in point, else the areatrigger that teleports into the map, else the instance
    // lock's entrance).
    // No entrance - the map is not one this tree can resolve - means the rule does
    // not apply and the caller keeps the old behaviour.
    Optional<TeleportLocation> const entrance = me->GetDungeonEntrance();
    if (!entrance)
    {
        auto const ctx = sBotQuestMgr->GetCombatContext(me);
        BotEvent("Combat", "death", "no_entrance").Bot(me).Span(ctx.Attempt, ctx.Trip)
            .UInt("map", me->GetMapId()).UInt("instance_id", me->GetMap() ? me->GetMap()->GetInstanceId() : 0)
            .Str("reason", "no areatrigger or instance-lock entrance resolves for this map; the bot keeps the framework revive").Emit();
        ResetDungeonDeath();
        return false;
    }

    me->CombatStop(true);

    float const x = entrance->Location.GetPositionX();
    float const y = entrance->Location.GetPositionY();
    float const z = entrance->Location.GetPositionZ();

    // The bot is dead or a ghost here, so the move is a teleport and the revive
    // follows it - the same near teleport `ReviveAwayFromCamp` uses, finished by
    // `BotMgr::AcknowledgeTeleport` on the bot's own session tick. The bot stands up
    // only once that tick has landed it: resurrected before, it stands alive at its
    // corpse until the ack, and a boss that reset beside the corpse engages it there.
    if (me->IsBeingTeleported() || me->GetExactDist(x, y, z) > BOT_DUNGEON_ENTRANCE_LANDED_YD)
    {
        if (!me->IsBeingTeleported())
            me->NearTeleportTo(x, y, z, entrance->Location.GetOrientation());
        return false;
    }
    me->ResurrectPlayer(1.0f);
    me->SpawnCorpseBones();
    me->RemovePlayerFlag(PLAYER_FLAGS_GHOST);
    me->SetStandState(UNIT_STAND_STATE_STAND);
    me->GetMotionMaster()->Clear();

    ResetDungeonDeath();
    sBotLootMgr->RepairEquipment(me);
    sBotQuestMgr->OnBotResurrected(me);
    WriteRevived("dungeon_entrance", 0.0f, now, &entrance->Location);
    return true;
}

BotAI::RezWait BotAI::ResolveRezWait(Player* corpse) const
{
    RezWait rez;
    rez.ReachYards = std::max(0.0f,
        sConfigMgr->GetFloatDefault("Bot.CorpseRecovery.RezReachYards", BOT_CORPSE_REZ_REACH_YARDS));

    if (!corpse || !corpse->IsInWorld())
        return rez;

    Group* const group = corpse->GetGroup();
    if (!group)
        return rez;

    // A map *id* is equal across two instances of the same map,
    // so the old `GetMapId()` test let a carrier in the *other* instance through -
    // and because two instances of a map share their landing point, that carrier's
    // 2-D distance to the corpse reads ~0, passing the reach bound too. The corpse
    // would then sit out the full `GroupRezWaitMs` for a resurrection that can
    // never arrive, which is this item's whole point inverted. The identity test is
    // `ResolvePartyAnchor`'s (`GetMap()`, not the id); the carrier it rejects is
    // remembered so the release names the instance instead of a distance of ~0 yd.
    Player* elsewhere = nullptr;
    uint32 elsewhereSpellId = 0;

    float nearest = 0.0f;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == corpse || !member->IsInWorld() || !member->IsAlive())
            continue;

        // The capability, not a class list: `ResurrectSpellOf` is the
        // spellbook-by-effect scan, and it answers exactly the user's rule - "does
        // this member have the ability to resurrect others" - with the id of
        // either its class's out-of-combat resurrection or the battle res it
        // brings. A member that carries none (a hunter, or a healer class whose
        // ability it never learned) is not a carrier, while a death knight's Raise
        // Ally is. It is also the *same* query that decides whether the
        // assistant can actually raise the corpse, so the wait cannot promise
        // something the cast path will not deliver.
        uint32 const spellId = sBotRotationMgr->ResurrectSpellOf(member);
        if (!spellId)
            continue;

        // Identity, before the distance test: a carrier in another instance of this
        // map is not a carrier for *this* corpse, whatever its coordinates read.
        if (member->GetMap() != corpse->GetMap())
        {
            if (!elsewhere)
            {
                elsewhere = member;
                elsewhereSpellId = spellId;
            }
            continue;
        }

        float const dx = member->GetPositionX() - corpse->GetPositionX();
        float const dy = member->GetPositionY() - corpse->GetPositionY();
        float const distance = std::sqrt(dx * dx + dy * dy);

        // The nearest carrier is the one the decision log names, and the one the
        // bound is measured against: a carrier that can reach the corpse is worth
        // the wait even when a second carrier stands further off.
        if (rez.Carrier && distance >= nearest)
            continue;

        rez.Carrier = member;
        rez.SpellId = spellId;
        rez.Distance = distance;
        nearest = distance;
    }

    if (!rez.Carrier)
    {
        // A carrier exists, but only in another instance of this map: nothing about
        // it can reach this corpse, so it is a release like any other - named as the
        // instance mismatch it is rather than as a distance of ~0 yd.
        if (elsewhere)
        {
            rez.Reason = RezWait::Shape::OtherInstance;
            rez.Carrier = elsewhere;
            rez.SpellId = elsewhereSpellId;
            return rez;
        }

        rez.Reason = RezWait::Shape::NoCarrier;
        return rez;
    }

    // Reach bound: a carrier that is alive but cannot reach the
    // corpse buys nothing. This is *not* a bare distance - a carrier that can walk
    // over is worth the wait, which is why the bound is the instance's own scale
    // (`Bot.CorpseRecovery.RezReachYards`) rather than the assistant's cast range.
    if (rez.Distance > rez.ReachYards)
    {
        rez.Reason = RezWait::Shape::CarrierTooFar;
        return rez;
    }

    rez.Reason = RezWait::Shape::Carrier;
    return rez;
}

bool BotAI::HandleCorpseRecovery(uint32 /*diff*/)
{
    if (me->IsAlive() && !me->HasPlayerFlag(PLAYER_FLAGS_GHOST))
    {
        _corpseRecoveryStartMs = 0;
        _graveyardRevive.reset();
        ResetDungeonDeath();
        return false;
    }

    // A resurrect request outranks the corpse rules below. The
    // framework answers it on the bot's own session tick (`BotMgr::
    // AcceptResurrectRequest`), which runs *before* this AI tick in the same world
    // update, so a request can still be pending here only when the cast landed
    // later in the previous update - precisely the window in which the entrance
    // rule must not put the bot back at the dungeon's door or the four-second
    // recovery must not stand it up somewhere else: either would race the
    // resurrect and leave the request unanswered (a stale request the next death
    // clears). Holding costs nothing when the request is answered: the bot is then
    // alive and the early return above resets both timers.
    if (me->IsResurrectRequested())
        return true;

    uint32 const now = getMSTime();

    // Second half: the server-wide dungeon death rule. A player
    // who dies on a dungeon map is put back at the dungeon's *entrance* - a human by
    // her own release (`Player::RepopAtGraveyard`), a bot here, because it has no
    // client to release with. The rule is deliberately not under
    // `Bot.CorpseRecovery.*`: it is about where a dungeon death puts a player back,
    // and it applies to a human exactly as to a bot, so a bot whose own revive is
    // off (`Bot.CorpseRecovery.Enabled = 0`, or `InDungeons = 0`) still comes back.
    if (me->GetMap()->IsDungeon() && sConfigMgr->GetBoolDefault("Death.DungeonReviveAtEntrance", true))
    {
        if (HandleDungeonDeath(now))
            return true;

        // The rule did not apply (no entrance could be resolved for this map):
        // fall through to the bot's own revive, exactly as before.
        if (me->IsAlive())
            return false;
    }

    if (!sConfigMgr->GetBoolDefault("Bot.CorpseRecovery.Enabled", true))
        return true;

    // The recovery is a *survival* strategy: open-world questing depends on it (a
    // dead questing bot would hold its route forever with nothing to bring it
    // back). In a dungeon it defeats the run's own wipe detection: it
    // stands the dead party back up four seconds later, so the several
    // *simultaneously* dead members `Bot.Dungeon.WipeDeaths` counts essentially
    // never exist. The gate is dungeon-scoped on purpose - the open world keeps
    // the revive.
    if (me->GetMap()->IsDungeon() && !sConfigMgr->GetBoolDefault("Bot.CorpseRecovery.InDungeons", true))
        return true;

    if (!_corpseRecoveryStartMs)
    {
        _corpseRecoveryStartMs = now;
    }

    if (now - _corpseRecoveryStartMs < BOT_CORPSE_RECOVERY_DELAY_MS)
        return true;

    // Come back at full health, clear the corpse and the ghost flag, drop
    // combat and reset movement so the next behaviour tick starts clean.
    // *where* it comes back is part of that - a revive
    // inside the camp that killed the bot re-aggroes on the tick it stands up
    // (the same-two-coordinates death loop), so a live hostile within
    // BOT_WIPE_REVIVE_THREAT_YARDS of the corpse moves the point away from it
    // first. 0 keeps the old in-place revive.
    me->CombatStop(true);

    float const corpseX = me->GetPositionX();
    float const corpseY = me->GetPositionY();
    float reviveX = me->GetPositionX();
    float reviveY = me->GetPositionY();
    float reviveZ = me->GetPositionZ();

    // The repeat death at a step in the open world - the spirit healer's revive at the closest graveyard.
    // `DeathsAtStep` is the step's earlier deaths (`OnBotResurrected` counts this one after the revive), so 1 is the
    // second death at the step. The bot is still dead here, so the move is the near teleport and the revive follows it
    // (the order `ReviveAwayFromCamp` and `ReviveAtDungeonEntrance` use); `TeleportToSafeSpot` also drops the steering
    // state, and the teleport's acknowledgement (`BotMgr::AcknowledgeTeleport` -> `NoteTeleport`) ends an open routed
    // trip `teleported`, so the step plans its travel again from the graveyard. `DeathCount` is not reset: the
    // step's three-death give-up stays.
    // The bot stands up only once the teleport has landed it at the graveyard: resurrected before, it stands alive at
    // its corpse until the acknowledgement, and the creature that killed it engages it there and keeps that combat
    // across the teleport (no mount, the walk back fights it).
    if (_graveyardRevive && _graveyardRevive->GetMapId() != me->GetMapId())
        _graveyardRevive.reset();
    if (_graveyardRevive)
    {
        WorldLocation const graveyard = *_graveyardRevive;
        if (!me->IsBeingTeleported()
            && me->GetExactDist(graveyard.GetPositionX(), graveyard.GetPositionY(), graveyard.GetPositionZ()) > BOT_DUNGEON_ENTRANCE_LANDED_YD)
        {
            // The teleport did not land at the graveyard: send it again.
            if (!BotSteer::TeleportToSafeSpot(me, graveyard))
                _graveyardRevive.reset();
            return true;
        }
        if (me->IsBeingTeleported())
            return true;
    }

    if (!_graveyardRevive && !me->GetMap()->Instanceable()
        && sBotQuestMgr->GetCombatContext(me).DeathsAtStep >= BOT_GRAVEYARD_REVIVE_AFTER_DEATHS)
    {
        char const* method = "none";
        WorldLocation const graveyard = BotSteer::SafeSpot(me, method);
        float const graveyardYd = std::hypot(graveyard.GetPositionX() - corpseX, graveyard.GetPositionY() - corpseY);
        if (std::strcmp(method, "graveyard") == 0 && graveyard.GetMapId() == me->GetMapId()
            && graveyardYd > BOT_GRAVEYARD_REVIVE_MIN_YARDS && BotSteer::TeleportToSafeSpot(me, graveyard))
        {
            _graveyardRevive = graveyard;
            _graveyardReviveYd = graveyardYd;
            return true;
        }
    }

    if (_graveyardRevive)
    {
        float const graveyardYd = _graveyardReviveYd;
        _graveyardRevive.reset();
        // Combat that reached the bot while it lay dead ends with the revive.
        me->CombatStop(true);
        me->ResurrectPlayer(1.0f);
        me->SpawnCorpseBones();
        me->RemovePlayerFlag(PLAYER_FLAGS_GHOST);
        me->SetStandState(UNIT_STAND_STATE_STAND);
        me->GetMotionMaster()->Clear();

        _corpseRecoveryStartMs = 0;
        sBotLootMgr->RepairEquipment(me);
        sBotQuestMgr->OnBotResurrected(me);
        WriteRevived("graveyard", graveyardYd, now);
        sBotArchaeologyMgr->OnBotResurrected(me);
        return false;
    }

    float const reviveOffset = std::max(0.0f,
        sConfigMgr->GetFloatDefault("Bot.Dungeon.WipeReviveOffsetYards", BOT_WIPE_REVIVE_OFFSET_YARDS));
    ReviveSearch search;
    bool const moved = reviveOffset > 0.0f && ReviveAwayFromCamp(me, reviveOffset, reviveX, reviveY, reviveZ, search);
    if (!moved)
    {
        _evOffsetTried = search.Tried;
        _evOffsetNotClear = search.NotClear;
        _evOffsetNoFloor = search.NoFloor;
        _evOffsetNoWalk = search.NoWalk;
    }

    me->ResurrectPlayer(1.0f);
    me->SpawnCorpseBones();
    me->RemovePlayerFlag(PLAYER_FLAGS_GHOST);
    me->SetStandState(UNIT_STAND_STATE_STAND);
    me->GetMotionMaster()->Clear();

    // The position is the point the revive puts the bot at: without the reclaim-offset move
    // that is where it fell, and with it, the point the near teleport lands on
    // (`BotMgr::AcknowledgeTeleport`, the same tick).
    _corpseRecoveryStartMs = 0;
    sBotLootMgr->RepairEquipment(me);
    sBotQuestMgr->OnBotResurrected(me);
    WriteRevived(moved ? "offset" : "in_place", moved ? std::hypot(reviveX - corpseX, reviveY - corpseY) : 0.0f, now);
    sBotArchaeologyMgr->OnBotResurrected(me);
    return false;
}

// ---------------------------------------------------------------------------------------------
// The facing hold.
//
// A cast-time spell whose target must be in front (`SpellCastingRequirements.FacingCasterFlags`
// bit 1, read at cast end by `Spell::CheckRange`'s `HasInArc(M_PI)`) can be cast while moving when
// it has no Movement interrupt flag (Steady Shot 56641, Cobra Shot, a caster's spell under
// Spiritwalker's Grace or Ice Floes). The chase keeps moving the bot through such a cast
// (`IsMovementPreventedByCasting` is false), and `Unit::UpdateSplinePosition` turns it along its
// path on every movement update, so a bot backing off from a mob in melee faces its path at cast
// end and the core refuses the cast with SPELL_FAILED_UNIT_NOT_INFRONT. A player strafes with the
// target in front and turns with the mouse. The bot does the same: it holds the core's own
// spell-focus state (`UNIT_STATE_FOCUSING`, which `UpdateSplinePosition` honours and nothing else a
// player runs reads besides `SetInFront`/`PlayerAI`'s turn, both "do not turn" gates) and is
// re-faced every AI tick; a move that would take it away from the target is replaced by a strafe.
// ---------------------------------------------------------------------------------------------

namespace
{
    constexpr uint32 BOT_FACE_HOLD_STRAFE_POINT = 0x46484C44;  // the strafe's point-move id
    constexpr float BOT_FACE_HOLD_ARC_STEP_RAD = float(M_PI) / 90.0f;  // 2 degrees around the target per point
    constexpr size_t BOT_FACE_HOLD_ARC_MAX_POINTS = 250;      // one spline's path; a longer arc is re-launched
    constexpr float BOT_FACE_HOLD_ARC_PROBE_YD = 1.0f;         // yd of arc per collision probe
    constexpr float BOT_FACE_HOLD_ARC_MIN_STEP = 0.15f;        // yd: the shortest segment of the arc's path
    // yd from the target's centre: closer, the 4-degree step would fall under `BOT_FACE_HOLD_ARC_MIN_STEP`
    // and the bot stands for the cast instead.
    constexpr float BOT_FACE_HOLD_ARC_MIN_RADIUS = 0.15f / (float(M_PI) / 45.0f);
    constexpr int32 BOT_FACE_HOLD_ARC_PUSHBACK_MS = 1000;      // two half-second pushbacks
    constexpr uint32 BOT_FACE_HOLD_ARC_MAX_LAUNCHES = 3;       // arcs a cast may launch
    constexpr float BOT_FACE_HOLD_ARC_RECENTRE = 1.0f;         // yd the target may move off the arc's centre
    constexpr float BOT_FACE_HOLD_BACKWARD_DEG = 90.0f;        // a move further off the facing is a backpedal
    constexpr float BOT_FACE_HOLD_ARC_BACKWARD_DEG = 92.0f;    // ... and on the arc, off its centre (90 + half a 4-degree step)
    constexpr float BOT_FACE_HOLD_MIN_SEGMENT = 1.0f;          // yd

    float AngleOffDeg(float a, float b)
    {
        float d = std::fabs(Position::NormalizeOrientation(a - b));
        if (d > float(M_PI))
            d = 2.0f * float(M_PI) - d;
        return d * (180.0f / float(M_PI));
    }

    BotAI* BotAIOfCaster(Spell const* spell)
    {
        WorldObject* const caster = spell ? spell->GetCaster() : nullptr;
        if (!caster || caster->GetTypeId() != TYPEID_PLAYER)
            return nullptr;
        Player* const bot = caster->ToPlayer();
        if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
            return nullptr;
        return dynamic_cast<BotAI*>(bot->GetAI());
    }
}

void BotAI::NoteFacingCastStart(Spell const* spell)
{
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai)
        return;
    Player* const bot = ai->me;
    SpellInfo const* const info = spell->GetSpellInfo();
    if (spell->getState() != SPELL_STATE_PREPARING || spell->GetCastTime() <= 0
        || !(info->FacingCasterFlags & SPELL_FACING_FLAG_INFRONT)
        || spell->GetCurrentContainer() != CURRENT_GENERIC_SPELL
        || bot->GetCurrentSpell(CURRENT_GENERIC_SPELL) != spell)
        return;
    Unit* const target = spell->m_targets.GetUnitTarget();
    if (!target || target == bot)
        return;
    if (ai->_faceHold.Active)
        ai->ReleaseFaceHold("replaced");
    ai->StartFaceHold(spell, target);
}

void BotAI::NoteFacingCastCheck(Spell const* spell)
{
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai || !ai->_faceHold.Active || ai->_faceHold.CastId != spell->m_castId)
        return;
    // A teleport landing in the cast's last tick (the staging loop's `.bots teleport`) sets the
    // destination's orientation after the last AI tick re-faced the target, and this check runs
    // before the next one: the jumped bot is re-faced here, as that AI tick would have.
    Player* const bot = ai->me;
    float const dx = bot->GetPositionX() - ai->_faceHold.LastX, dy = bot->GetPositionY() - ai->_faceHold.LastY;
    if (dx * dx + dy * dy < 4.0f)
        return;
    if (Unit* const target = ObjectAccessor::GetUnit(*bot, ai->_faceHold.Target))
        bot->SetOrientation(bot->GetAbsoluteAngle(target));
    ai->_faceHold.Jumped = true;
}

void BotAI::NoteFacingCastEnd(Spell const* spell, char const* outcome)
{
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai || !ai->_faceHold.Active || ai->_faceHold.CastId != spell->m_castId)
        return;
    ai->ReleaseFaceHold(outcome);
}

namespace
{
    // A spell's cancelled attack is re-taken within this window: the rotation does not tick while the bot channels
    // (a channel such as Void Torrent or Mind Flay outlasts the cancel), and a fight that moved on longer ago is not the
    // cancelled one's.
    constexpr uint32 BOT_ATTACK_CANCEL_RETAKE_MS = 10000;
}

void BotAI::NoteAttackCancelled(Spell const* spell, Unit* victim, bool melee)
{
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai || !victim)
        return;
    ai->_attackCancelledVictim = victim->GetGUID();
    ai->_attackCancelledMs = getMSTime();
    ai->_attackCancelledSpell = spell->GetSpellInfo()->Id;
    ai->_attackCancelledMelee = melee;
}

Unit* BotAI::TakeAttackCancelledVictim(Player* bot, bool& melee, uint32& spellId)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai || ai->_attackCancelledVictim.IsEmpty())
        return nullptr;
    ObjectGuid const guid = ai->_attackCancelledVictim;
    ai->_attackCancelledVictim.Clear();
    if (getMSTimeDiff(ai->_attackCancelledMs, getMSTime()) > BOT_ATTACK_CANCEL_RETAKE_MS)
        return nullptr;
    Unit* const victim = ObjectAccessor::GetUnit(*bot, guid);
    if (!victim || !victim->IsAlive() || !bot->IsInCombatWith(victim) || !bot->IsValidAttackTarget(victim))
        return nullptr;
    // A spell whose purpose is to drop the attack (Vanish, Feign Death, a crowd control on the victim, an escape
    // while leaving or retreating) keeps it dropped: re-attacking would break the aura or the crowd control.
    if (bot->HasStealthAura() || bot->HasInvisibilityAura() || bot->HasUnitFlag2(UNIT_FLAG2_FEIGN_DEATH)
        || victim->HasBreakableByDamageCrowdControlAura()
        || sBotQuestMgr->IsLeaving(bot) || sBotQuestMgr->IsRetreating(bot))
        return nullptr;
    // The cancelling spell is itself the escape when it grants stealth, invisibility or feign death (its aura may
    // land after the cancel, or be gone again by the retake).
    if (SpellInfo const* const cancelInfo = sSpellMgr->GetSpellInfo(ai->_attackCancelledSpell, bot->GetMap()->GetDifficultyID()))
        if (cancelInfo->HasAura(SPELL_AURA_MOD_STEALTH) || cancelInfo->HasAura(SPELL_AURA_MOD_INVISIBILITY)
            || cancelInfo->HasAura(SPELL_AURA_FEIGN_DEATH))
            return nullptr;
    melee = ai->_attackCancelledMelee;
    spellId = ai->_attackCancelledSpell;
    return victim;
}

float BotAI::FaceHoldHeadingDeg(Unit const* target) const
{
    (void)target;
    Movement::MoveSpline const* const spline = me->movespline.get();
    if (!spline || spline->Finalized() || spline->onTransport || !spline->Initialized())
        return -1.0f;
    G3D::Vector3 const& dest = spline->FinalDestination();
    if (me->GetExactDist2d(dest.x, dest.y) < 0.2f)
        return -1.0f;
    // The spline's own direction at the bot's point (`ComputePosition`'s derivative), against the
    // bot's facing - which the hold keeps on the target bearing, re-set once per AI tick. That is the
    // player's movement key relative to the character: above 90 degrees is a backpedal.
    Movement::Location const loc = spline->ComputePosition();
    return AngleOffDeg(loc.orientation, me->GetOrientation());
}

bool BotAI::IssueFaceHoldStrafe(Unit* target)
{
    if (me->HasUnitState(UNIT_STATE_NOT_MOVE | UNIT_STATE_LOST_CONTROL) || me->GetVehicle() || me->IsInFlight())
        return false;

    Spell const* const spell = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    int32 const leftMs = spell ? std::max(spell->GetTimer(), 0) : 0;
    // Run speed times the cast's remaining time plus `BOT_FACE_HOLD_ARC_PUSHBACK_MS`: a hit pushes
    // the cast back (Steady Shot held 2.2-2.7 s of its 1.7 s under a melee mob), and an arc that ends
    // first costs a second launch. The cast's end re-installs the chase over whatever is left.
    float const length = me->GetSpeed(MOVE_RUN) * float(leftMs + BOT_FACE_HOLD_ARC_PUSHBACK_MS) / 1000.0f;
    // The arc is centred on the target's current position, starts at the bot's angle around it and
    // its current distance, and turns inward by `BOT_FACE_HOLD_ARC_BIAS_DEG` (the radius shrinks along
    // the path, never below the hitboxes plus CONTACT_DISTANCE, nor below where it starts).
    // The arc starts where `MoveSplineInit::Launch` will start it: the position the running spline
    // computes now (it can be a few centimetres ahead of the unit's last update), else the unit's.
    // `MotionMaster::DirectAdd` only queues the arc's generator: it is initialised, and its spline
    // launched, in the next MotionMaster update - after the next spline update has carried the bot
    // further along the move it is on. From a closing chase that put the launch point a step nearer
    // the target than the arc's first point (a 108-degree first segment), and on a re-launch it can
    // pass that point. So the running move stops here, where the arc is planned from.
    if (me->movespline->Initialized() && !me->movespline->Finalized())
        me->StopMoving();
    Position start = me->GetPosition();
    if (me->movespline->Initialized() && !me->movespline->Finalized() && !me->movespline->onTransport)
    {
        Movement::Location const loc = me->movespline->ComputePosition();
        start.Relocate(loc.x, loc.y, loc.z);
    }
    float const r0 = target->GetExactDist2d(&start);
    if (length < BOT_FACE_HOLD_MIN_SEGMENT || r0 < BOT_FACE_HOLD_ARC_MIN_RADIUS)
        return false;
    float const floor = std::max(BOT_FACE_HOLD_ARC_MIN_RADIUS,
        std::min(r0, me->GetCombatReach() + target->GetCombatReach() + CONTACT_DISTANCE));
    float const theta0 = target->GetAbsoluteAngle(&start);
    float const cx = target->GetPositionX(), cy = target->GetPositionY();
    // Points 2-4 degrees apart around the target. A straight segment between two
    // points at one radius ends heading Δθ/2 outward, so each point's radius is the previous one's
    // times cos(Δθ) (less a hair): every segment then ends at or just under 90 degrees off the bearing
    // to the centre and starts Δθ/2 (1 degree) inward - the arc's whole inward bias. The radius never
    // drops below the hitboxes plus CONTACT_DISTANCE (nor below where it starts).
    // Δθ per point: 2 degrees, widened so a segment stays at least `BOT_FACE_HOLD_ARC_MIN_STEP` long
    // (`MoveSplineInitArgs::_checkPathLengths` refuses a path with a segment under 0.1 yd), at most
    // 4 degrees - so the inward bias Δθ/2 never exceeds 2 degrees.
    auto stepFor = [](float r) { return std::clamp(BOT_FACE_HOLD_ARC_MIN_STEP / std::max(r, 0.1f), BOT_FACE_HOLD_ARC_STEP_RAD, 2.0f * BOT_FACE_HOLD_ARC_STEP_RAD); };

    // The path for one side. The collision walk (`MovePositionToFirstCollision`: the vmap ray and the
    // ground under it) is probed once per `BOT_FACE_HOLD_ARC_PROBE_YD` of arc, from the last probed
    // point to the current one; the points between take their height from the two probes. The path is
    // clipped at the last good probe. Side +1 is the bot's left with the target in front: its angle
    // around the target falls (clockwise); side -1 turns it counter-clockwise.
    uint32 probes = 0;
    auto build = [&](int8 side, Movement::PointsArray& path) -> bool
    {
        path.clear();
        path.emplace_back(start.GetPositionX(), start.GetPositionY(), start.GetPositionZ());
        Position probed = start;                  // the last probed (good) point
        std::vector<G3D::Vector3> pending;        // planned points since it, z not yet known
        float sincePending = 0.0f;
        float theta = theta0, r = r0, walked = 0.0f;
        float px = start.GetPositionX(), py = start.GetPositionY();

        auto flush = [&]() -> bool
        {
            if (pending.empty())
                return true;
            G3D::Vector3 const& last = pending.back();
            float const chord = probed.GetExactDist2d(last.x, last.y);
            Position reached = probed;
            ++probes;
            me->MovePositionToFirstCollision(reached, chord, probed.GetAbsoluteAngle(last.x, last.y) - me->GetOrientation());
            if (reached.GetExactDist2d(last.x, last.y) > 0.1f * chord + 0.05f)
            {
                _faceHold.ArcClipped = true;
                pending.clear();
                return false;
            }
            float const z0 = probed.GetPositionZ(), z1 = reached.GetPositionZ();
            float along = 0.0f;
            float lx = probed.GetPositionX(), ly = probed.GetPositionY();
            for (G3D::Vector3 const& point : pending)
            {
                along += std::hypot(point.x - lx, point.y - ly);
                lx = point.x;
                ly = point.y;
                float const t = sincePending > 0.0f ? std::min(1.0f, along / sincePending) : 1.0f;
                path.emplace_back(point.x, point.y, z0 + (z1 - z0) * t);
            }
            probed.Relocate(last.x, last.y, z1);
            pending.clear();
            sincePending = 0.0f;
            return true;
        };

        while (walked < length && path.size() + pending.size() < BOT_FACE_HOLD_ARC_MAX_POINTS)
        {
            float const dTheta = stepFor(r);
            float const rNext = std::max(floor, r * std::cos(dTheta) * (1.0f - 0.0002f));
            theta -= float(side) * dTheta;
            float const x = cx + rNext * std::cos(theta), y = cy + rNext * std::sin(theta);
            float const segment = std::hypot(x - px, y - py);
            pending.emplace_back(x, y, probed.GetPositionZ());
            sincePending += segment;
            walked += segment;
            px = x;
            py = y;
            r = rNext;
            if (sincePending >= BOT_FACE_HOLD_ARC_PROBE_YD && !flush())
                break;
        }
        flush();
        // The arc ends before a closed door it would cross (the server has no collision with a door).
        if (path.size() >= 2 && BotDoorRows::CutBotMove(me, path, "face_hold_arc") == 2)
            return false;
        return path.size() >= 2;
    };

    Movement::PointsArray path;
    _faceHold.ArcClipped = false;
    int8 side = _faceHold.Side;
    if (side == 0)
    {
        // The party slot's side of the target first (`ResolveFollowSlot`'s angle re-centred on the
        // enemy, as `UpdateCombatPosture` uses it), else the side whose first step is clear, left first.
        side = 1;
        if (Group* const group = me->GetGroup())
        {
            Player* const leader = ObjectAccessor::FindConnectedPlayer(group->GetLeaderGUID());
            FollowSlot const slot = ResolveFollowSlot(me, leader && leader != me ? leader : nullptr);
            float d = Position::NormalizeOrientation(target->ToAbsoluteAngle(slot.Angle) - theta0);
            if (d > float(M_PI))
                d -= 2.0f * float(M_PI);
            side = d > 0.0f ? int8(-1) : int8(1);
        }
    }
    if (!build(side, path))
    {
        side = int8(-side);
        if (!build(side, path))
        {
            _faceHold.Probes += probes;
            _faceHold.MaxLaunchProbes = std::max(_faceHold.MaxLaunchProbes, probes);
            return false;
        }
    }

    _faceHold.Side = side;
    ++_faceHold.Segments;
    _faceHold.Probes += probes;
    _faceHold.MaxLaunchProbes = std::max(_faceHold.MaxLaunchProbes, probes);
    _faceHold.ArcCenterX = cx;
    _faceHold.ArcCenterY = cy;
    // One spline per arc, launched with the face-the-target flag so watching clients see the
    // bot strafe with its target in front (`MONSTER_MOVE_FACING_TARGET`, `MovementPackets.cpp`'s
    // `MovementSpline` writer); the server keeps the facing through `UNIT_STATE_FOCUSING`.
    ObjectGuid const targetGuid = target->GetGUID();
    Player* const bot = me;
    me->GetMotionMaster()->LaunchMoveSpline([path = std::move(path), targetGuid, bot](Movement::MoveSplineInit& init)
    {
        // Linear (no `SetSmooth`): a Catmull-Rom spline's first virtual point lies a full yard along
        // the bot's facing (`SplineBase::InitCatmullRom`), and against points this close it loops the
        // first segments outward; the dense straight segments above already bound the heading.
        init.MovebyPath(path);
        // Full-precision points: the packed path is quantised to 0.25 yd, coarser than the arc's step.
        init.SetUncompressed();
        init.SetWalk(false);
        if (Unit* const facing = ObjectAccessor::GetUnit(*bot, targetGuid))
            init.SetFacing(facing);
    }, BOT_FACE_HOLD_STRAFE_POINT, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
    return true;
}

bool BotAI::FaceHoldChaseAway(Unit const* target, float margin) const
{
    MotionMaster* const motion = me->GetMotionMaster();
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != CHASE_MOTION_TYPE)
        return false;
    ChaseMovementGenerator const* const chase = dynamic_cast<ChaseMovementGenerator const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
    if (!chase || chase->GetTarget() != target)
        return false;
    // `ChaseMovementGenerator::Update`'s floor: the range's minimum plus both hitboxes, or
    // CONTACT_DISTANCE for the bare chase. In the core's measure (`PositionOkay`'s `IsInDist`, the 3D
    // centre distance): a target on a ledge over the bot is outside the floor however close in 2D.
    float const floor = chase->GetRange() ? chase->GetRange()->MinRange + me->GetCombatReach() + target->GetCombatReach()
        : CONTACT_DISTANCE;
    return me->GetExactDist(target) < floor + margin;
}

void BotAI::NoteActiveChaseSplit(Unit const* target, char const* where)
{
    MotionMaster* const motion = me->GetMotionMaster();
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != CHASE_MOTION_TYPE)
        return;
    ChaseMovementGenerator const* const chase = dynamic_cast<ChaseMovementGenerator const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
    if (!chase || chase->GetTarget() != target)
        return;
    float const floor = chase->GetRange() ? chase->GetRange()->MinRange + me->GetCombatReach() + target->GetCombatReach()
        : CONTACT_DISTANCE;
    NoteChaseFloorSplit(target, floor, 0.5f, where);
}

void BotAI::NoteChaseFloorSplit(Unit const* target, float floor, float margin, char const* where)
{
    if (!target || _faceHold.SplitLogged)
        return;
    float const d2 = me->GetExactDist2d(target);
    float const d3 = me->GetExactDist(target);
    if ((d2 < floor + margin) == (d3 < floor + margin))
        return;
    _faceHold.SplitLogged = true;
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "chase_floor_split").Str("where", where)
        .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Real("d2", d2).Real("d3", d3)
        .Real("dz", me->GetPositionZ() - target->GetPositionZ()).Real("chase_floor", floor).Real("margin", margin)
        .Bool("held", d3 < floor + margin).Emit();
}

void BotAI::SaveFaceHoldChase()
{
    MotionMaster* const motion = me->GetMotionMaster();
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != CHASE_MOTION_TYPE)
        return;
    ChaseMovementGenerator const* const chase = dynamic_cast<ChaseMovementGenerator const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
    if (!chase || !chase->GetTarget())
        return;
    _faceHold.RestoreTarget = chase->GetTarget()->GetGUID();
    _faceHold.RestoreHasRange = bool(chase->GetRange());
    if (Optional<ChaseRange> const& range = chase->GetRange())
    {
        _faceHold.RestoreMin = range->MinRange;
        _faceHold.RestoreMinTol = range->MinTolerance;
        _faceHold.RestoreMaxTol = range->MaxTolerance;
        _faceHold.RestoreMax = range->MaxRange;
    }
    _faceHold.RestoreHasAngle = bool(chase->GetAngle());
    if (Optional<ChaseAngle> const& angle = chase->GetAngle())
    {
        _faceHold.RestoreAngle = angle->RelativeAngle;
        _faceHold.RestoreAngleTol = angle->Tolerance;
    }
}

void BotAI::BeginFaceHoldStrafe(Unit* target, char const* why)
{
    MotionMaster* const motion = me->GetMotionMaster();
    // The hold's measures - d3 the core chase's (IsInDist), d2 the horizontal one, and the floor of the chase
    // on this target before the strafe replaces it (its range's minimum plus both hitboxes; both hitboxes when no chase
    // holds a range).
    float chaseFloor = me->GetCombatReach() + target->GetCombatReach();
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        if (ChaseMovementGenerator const* const chase = dynamic_cast<ChaseMovementGenerator const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE)))
            if (chase->GetTarget() == target)
                chaseFloor = chase->GetRange() ? chase->GetRange()->MinRange + me->GetCombatReach() + target->GetCombatReach() : CONTACT_DISTANCE;
    if (_faceHold.RestoreTarget.IsEmpty())
        SaveFaceHoldChase();
    // A cast-time spell with the Movement interrupt flag that the bot cannot cast while moving is cancelled by
    // the strafe (`Spell::CheckMovement`, `Unit::CanCastSpellWhileMoving`): the bot stands for it.
    SpellInfo const* const holdSpell = sSpellMgr->GetSpellInfo(_faceHold.SpellId, me->GetMap()->GetDifficultyID());
    bool const movingCast = !holdSpell || me->CanCastSpellWhileMoving(holdSpell)
        || !holdSpell->InterruptFlags.HasFlag(SpellInterruptFlags::Movement);
    _faceHold.MovingCast = movingCast;
    if (movingCast && IssueFaceHoldStrafe(target))
        _faceHold.Strafe = true;
    else
    {
        // Neither side is clear, or the spell cannot be cast while moving: stand and cast.
        _faceHold.StandStill = true;
        motion->Clear(MOTION_PRIORITY_NORMAL);
        me->StopMoving();
    }

    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "strafe_for_cast").Str("target", target->GetName())
        .UInt("entry", target->GetEntry()).UInt("spell", _faceHold.SpellId).Str("replaced", why)
        .Str("side", _faceHold.Side > 0 ? "left" : (_faceHold.Side < 0 ? "right" : "none"))
        .Bool("stand_still", _faceHold.StandStill).Bool("moving_cast", movingCast).Real("distance", me->GetDistance(target))
        .Real("d2", me->GetExactDist2d(target)).Real("d3", me->GetExactDist(target)).Real("dz", me->GetPositionZ() - target->GetPositionZ())
        .Real("chase_floor", chaseFloor).Emit();
}

void BotAI::StartFaceHold(Spell const* spell, Unit* target)
{
    _faceHold = FaceHold();
    _faceHold.Active = true;
    _faceHold.CastId = spell->m_castId;
    _faceHold.SpellId = spell->GetSpellInfo()->Id;
    _faceHold.Target = target->GetGUID();
    _faceHold.StartMs = getMSTime();
    _faceHold.CastMs = spell->GetCastTime();
    _faceHold.StartDistance = me->GetDistance(target);
    _faceHold.BotStartX = me->GetPositionX();
    _faceHold.BotStartY = me->GetPositionY();
    _faceHold.TargetStartX = target->GetPositionX();
    _faceHold.TargetStartY = target->GetPositionY();
    _faceHold.LastX = me->GetPositionX();
    _faceHold.LastY = me->GetPositionY();
    if (SpellInfo const* const castInfo = spell->GetSpellInfo())
        _faceHold.MovingCast = me->CanCastSpellWhileMoving(castInfo) || !castInfo->InterruptFlags.HasFlag(SpellInterruptFlags::Movement);

    // The heading of the move under way, against the bearing to the target (not yet the facing).
    float headingDeg = -1.0f;
    {
        Movement::MoveSpline const* const spline = me->movespline.get();
        if (spline && spline->Initialized() && !spline->Finalized() && !spline->onTransport)
        {
            G3D::Vector3 const& dest = spline->FinalDestination();
            if (me->GetExactDist2d(dest.x, dest.y) >= 0.2f)
                headingDeg = AngleOffDeg(spline->ComputePosition().orientation, me->GetAbsoluteAngle(target));
        }
    }
    bool const wasMoving = headingDeg >= 0.0f;

    me->AddUnitState(UNIT_STATE_FOCUSING);
    me->SetOrientation(me->GetAbsoluteAngle(target));

    // An away move: the spline under way heads more than 90 degrees off the target, or the active
    // chase holds a band the target stands inside (it re-paths away on its next update -
    // `ChaseMovementGenerator::Update`'s minRange test, hitboxes included).
    NoteActiveChaseSplit(target, "cast_start");
    bool const chaseAway = FaceHoldChaseAway(target, 0.5f);
    bool const splineAway = headingDeg > 90.0f;
    char const* why = splineAway ? "away_spline" : (chaseAway ? "chase_band" : "none");

    if (splineAway || chaseAway)
    {
        SaveFaceHoldChase();
        BeginFaceHoldStrafe(target, why);
    }

    // `moving` = the bot moves during the held cast: it was moving at cast start, or the hold set it
    // strafing.
    bool const moving = wasMoving || _faceHold.Strafe;
    char const* const side = _faceHold.Side > 0 ? "left" : (_faceHold.Side < 0 ? "right" : "none");
    TC_LOG_INFO("bots", "Bot '{}' face_hold: spell {} target '{}' distance {:.1f} moving {} was_moving {} strafe {} side {} heading_deg {:.0f} replaced {} cast_ms {}",
        me->GetName(), _faceHold.SpellId, target->GetName(), _faceHold.StartDistance, moving ? 1 : 0, wasMoving ? 1 : 0,
        _faceHold.Strafe ? 1 : 0, side, headingDeg, why, _faceHold.CastMs);
    BotEvent("Combat", "rotation", "cast").Bot(me).Str("what", "face_hold").UInt("spell", _faceHold.SpellId).Str("target", target->GetName())
        .Real("distance", _faceHold.StartDistance).Bool("moving", moving).Bool("was_moving", wasMoving).Bool("strafe", _faceHold.Strafe)
        .Bool("moving_cast", _faceHold.MovingCast).Bool("stand_still", _faceHold.StandStill).Str("side", side).Real("heading_deg", headingDeg).Str("replaced", why).Int("cast_ms", _faceHold.CastMs).Emit();
}

bool BotAI::SampleFaceHoldApproach()
{
    float const dx = me->GetPositionX() - _faceHold.LastX;
    float const dy = me->GetPositionY() - _faceHold.LastY;
    // A teleport is not a step: a run at most covers a yard between two AI ticks.
    bool const jumped = dx * dx + dy * dy >= 4.0f;
    if (!jumped)
        _faceHold.SelfApproachYd += dx * std::cos(me->GetOrientation()) + dy * std::sin(me->GetOrientation());
    _faceHold.LastX = me->GetPositionX();
    _faceHold.LastY = me->GetPositionY();
    return jumped;
}

void BotAI::ReleaseFaceHold(char const* outcome)
{
    if (!_faceHold.Active)
        return;
    if (me->IsInWorld())
        SampleFaceHoldApproach();
    _faceHold.Active = false;
    me->ClearUnitState(UNIT_STATE_FOCUSING);

    Unit* const target = me->IsInWorld() ? ObjectAccessor::GetUnit(*me, _faceHold.Target) : nullptr;
    float const endDistance = target ? me->GetDistance(target) : -1.0f;
    // The bot's own move, measured against where the target stood at cast start: how far it walked
    // and how much of that took it toward (negative) or away from (positive) that spot - a strafe
    // stays near 0 whatever the mob does after it.
    float const movedYd = me->GetExactDist2d(_faceHold.BotStartX, _faceHold.BotStartY);
    float const radialYd = me->GetExactDist2d(_faceHold.TargetStartX, _faceHold.TargetStartY)
        - Position(_faceHold.BotStartX, _faceHold.BotStartY).GetExactDist2d(_faceHold.TargetStartX, _faceHold.TargetStartY);
    TC_LOG_INFO("bots", "Bot '{}' face_hold_end: spell {} target '{}' outcome {} distance_start {:.1f} distance_end {:.1f} moved_yd {:.1f} radial_yd {:.1f} self_approach_yd {:.1f} strafe {} segments {} max_heading_deg {:.1f} max_centre_heading_deg {:.1f} jumped {} probes {} probes_max_launch {} held_ms {}",
        me->GetName(), _faceHold.SpellId, target ? target->GetName() : std::string("?"), outcome, _faceHold.StartDistance, endDistance,
        movedYd, radialYd, _faceHold.SelfApproachYd, _faceHold.Strafe ? 1 : 0, _faceHold.Segments, _faceHold.MaxHeadingDeg, _faceHold.MaxCentreHeadingDeg, _faceHold.Jumped ? 1 : 0, _faceHold.Probes, _faceHold.MaxLaunchProbes, getMSTimeDiff(_faceHold.StartMs, getMSTime()));
    BotEvent("Combat", "rotation", "cast").Bot(me).Str("what", "face_hold_end").UInt("spell", _faceHold.SpellId)
        .Str("outcome", outcome).Real("distance_start", _faceHold.StartDistance).Real("distance_end", endDistance)
        .Real("moved_yd", movedYd).Real("radial_yd", radialYd).Real("self_approach_yd", _faceHold.SelfApproachYd)
        .Bool("strafe", _faceHold.Strafe).UInt("segments", _faceHold.Segments).Real("max_heading_deg", _faceHold.MaxHeadingDeg).Real("max_centre_heading_deg", _faceHold.MaxCentreHeadingDeg)
        .Bool("jumped", _faceHold.Jumped).UInt("probes", _faceHold.Probes).UInt("probes_max_launch", _faceHold.MaxLaunchProbes).Emit();

    // The back-off the strafe replaced resumes now: the next cast (often started on the very next
    // AI tick) must find the chase - and its band - back, not the strafe's point move.
    // A cancel runs inside `InterruptNonMeleeSpells` - from a logout's `CleanupBeforeRemoveFromMap`
    // or a teleport among others - where a new movement generator has no business: that restore
    // waits for the next AI tick. The cast-end paths (`_cast`, `finish`) run in the bot's own spell
    // update and restore now, so a cast started on the very next tick finds the band back.
    if ((_faceHold.Strafe || _faceHold.StandStill) && !_faceHold.RestoreTarget.IsEmpty())
    {
        if (!strcmp(outcome, "landed") || !strcmp(outcome, "refused"))
            RestoreFaceHoldChase();
        else
            _faceHold.RestorePending = true;
    }
}

void BotAI::RestoreFaceHoldChase()
{
    if (!me->IsInWorld() || !me->IsAlive() || me->IsBeingTeleported())
        return;
    Unit* const target = ObjectAccessor::GetUnit(*me, _faceHold.RestoreTarget);
    if (!target || !target->IsInWorld() || !target->IsAlive() || target->GetMap() != me->GetMap() || !me->IsValidAttackTarget(target)
        || me->GetDistance(target) > 40.0f)
        return;
    MotionMaster* const motion = me->GetMotionMaster();
    MovementGeneratorType const type = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (type != POINT_MOTION_TYPE && type != IDLE_MOTION_TYPE)
        return;
    Optional<ChaseRange> range;
    if (_faceHold.RestoreHasRange)
        range.emplace(_faceHold.RestoreMin, _faceHold.RestoreMinTol, _faceHold.RestoreMaxTol, _faceHold.RestoreMax);
    Optional<ChaseAngle> angle;
    if (_faceHold.RestoreHasAngle)
        angle.emplace(_faceHold.RestoreAngle, _faceHold.RestoreAngleTol);
    if (!MayMove(MoveOwner::FaceHold, "RestoreFaceHoldChase"))
        return;
    if (!BotSteer::SteerBeyondHorizon(me, target, "chase"))
        motion->MoveChase(target, range, angle);
    _nextBandRetryMs = 0;
}

void BotAI::UpdateFaceHold()
{
    if (_faceHold.Active)
    {
        Spell const* const current = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        Unit* const target = me->IsInWorld() ? ObjectAccessor::GetUnit(*me, _faceHold.Target) : nullptr;
        if (!me->IsInWorld() || !me->IsAlive() || !target || !current || current->m_castId != _faceHold.CastId
            || current->getState() != SPELL_STATE_PREPARING)
        {
            // The target despawned or left the map mid-cast (a summon gone at its hp floor): the
            // hold has nothing to face. Anything else is a cast the core ended without a hook call.
            ReleaseFaceHold(me->IsInWorld() && me->IsAlive() && !target && current && current->m_castId == _faceHold.CastId
                ? "target_gone" : "stale");
        }
        else
        {
            // A chase on the target that the target has walked inside the floor of (it was closing
            // in at cast start) re-paths away on its next update: the strafe takes over first. The
            // chase generator itself stops a focusing player rather than back it off.
            if (!_faceHold.Strafe && !_faceHold.StandStill)
                NoteActiveChaseSplit(target, "mid_cast");
            if (!_faceHold.Strafe && !_faceHold.StandStill && FaceHoldChaseAway(target, 0.5f))
                BeginFaceHoldStrafe(target, "chase_band_mid_cast");

            // A teleport mid-cast (a near one is applied after the bot's update, `IsBeingTeleported`)
            // moves the bot off its arc: no arc is launched from the old position, and the move
            // sampled across the jump is not the arc's.
            // A jump - a teleport - ends the strafe for the rest of the cast: the bot stands where it
            // landed (the cast's end still restores the chase). No arc is launched from the landing.
            bool const jumped = me->IsBeingTeleported() || SampleFaceHoldApproach();
            if (jumped)
            {
                _faceHold.Jumped = true;
                // Once the teleport is applied the bot carries the destination's orientation, and
                // the sample above has moved LastX/LastY to the landing spot, so the cast-end check's
                // own jump test would not see it: re-face here. While the teleport is still pending,
                // LastX/LastY are untouched and `NoteFacingCastCheck` covers it.
                if (!me->IsBeingTeleported())
                    me->SetOrientation(me->GetAbsoluteAngle(target));
                if (_faceHold.Strafe || !_faceHold.StandStill)
                {
                    bool const wasStrafing = _faceHold.Strafe;
                    _faceHold.Strafe = false;
                    _faceHold.StandStill = true;
                    if (wasStrafing && !me->IsBeingTeleported())
                    {
                        me->GetMotionMaster()->Clear(MOTION_PRIORITY_NORMAL);
                        me->StopMoving();
                    }
                }
                return;
            }
            // The movement the last update ran, against the facing the last tick set.
            float const heading = jumped ? -1.0f : FaceHoldHeadingDeg(target);
            if (heading > _faceHold.MaxHeadingDeg)
                _faceHold.MaxHeadingDeg = heading;
            // On the strafe's arc the backward test reads the arc's own geometry: the spline against
            // the bearing to the arc's centre (the target's position at launch, re-centred once the
            // target drifts a yard off it), where a straight segment of the circle ends at most half a
            // step (2 degrees) outward once the radius is at its hitbox floor. Any other move reads
            // against the facing, at 90 degrees.
            float centreHeading = -1.0f;
            if (_faceHold.Strafe && heading >= 0.0f
                && me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
                centreHeading = AngleOffDeg(me->movespline->ComputePosition().orientation,
                    me->GetAbsoluteAngle(_faceHold.ArcCenterX, _faceHold.ArcCenterY));
            if (centreHeading > _faceHold.MaxCentreHeadingDeg)
                _faceHold.MaxCentreHeadingDeg = centreHeading;
            bool const backward = centreHeading >= 0.0f ? centreHeading > BOT_FACE_HOLD_ARC_BACKWARD_DEG
                : heading > BOT_FACE_HOLD_BACKWARD_DEG;
            if (backward && !_faceHold.WarnedBackward)
            {
                _faceHold.WarnedBackward = true;
                MovementGeneratorType const type = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
                // The same spline direction against the bearing to the arc's centre (where the target
                // stood when the arc was launched) and the target's drift off that centre.
                TC_LOG_WARN("bots", "Bot '{}' face_hold backward_move: spell {} target '{}' heading_deg {:.0f} centre_heading_deg {:.0f} target_drift_yd {:.2f} centre_r {:.2f} distance {:.1f} motion {} strafe {}",
                    me->GetName(), _faceHold.SpellId, target->GetName(), heading, centreHeading,
                    target->GetExactDist2d(_faceHold.ArcCenterX, _faceHold.ArcCenterY), me->GetExactDist2d(_faceHold.ArcCenterX, _faceHold.ArcCenterY),
                    me->GetDistance(target), uint32(type), _faceHold.Strafe ? 1 : 0);
                BotEvent("Combat", "rotation", "cast").Bot(me).Str("what", "face_hold_backward_move").UInt("spell", _faceHold.SpellId)
                    .Str("target", target->GetName()).Real("heading_deg", heading).Real("distance", me->GetDistance(target))
                    .UInt("motion", uint32(type)).Bool("strafe", _faceHold.Strafe).Emit();
            }

            me->SetOrientation(me->GetAbsoluteAngle(target));

            // Re-launch the arc only when the target has moved more than a yard off its centre, or
            // the arc ended (it ran out, or a collision clipped it) or was replaced before the cast.
            if (_faceHold.Strafe)
            {
                bool const ended = me->movespline->Finalized()
                    || me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE;
                bool const recentre = target->GetExactDist2d(_faceHold.ArcCenterX, _faceHold.ArcCenterY) > BOT_FACE_HOLD_ARC_RECENTRE;
                // Not in the cast's last quarter second: its end re-installs the chase anyway.
                bool const castLeft = current->GetTimer() > 250;
                // At most `BOT_FACE_HOLD_ARC_MAX_LAUNCHES` arcs a cast: a target that keeps moving off
                // the centre (one evading home at its hp floor) leaves the bot standing for the rest.
                if ((ended || recentre) && castLeft
                    && (_faceHold.Segments >= BOT_FACE_HOLD_ARC_MAX_LAUNCHES || !IssueFaceHoldStrafe(target)))
                {
                    _faceHold.Strafe = false;
                    _faceHold.StandStill = true;
                    me->GetMotionMaster()->Clear(MOTION_PRIORITY_NORMAL);
                    me->StopMoving();
                }
            }
            else if (heading > 90.0f && !_faceHold.StandStill)
            {
                // Something walked the bot away mid-cast: the same replacement as at cast start - a strafe
                // for a spell castable while moving, a stop for any other.
                BeginFaceHoldStrafe(target, "away_mid_cast");
            }
            return;
        }
    }

    if (_faceHold.RestorePending && !_faceHold.Active)
    {
        _faceHold.RestorePending = false;
        RestoreFaceHoldChase();
    }
}

// ---------------------------------------------------------------------------------------------
// Combat facing for every bot.
//
// Measurement: a swing refused for facing (`Unit::DoMeleeAttackIfReady`'s 120-degree arc) is one
// `swing_bad_facing` episode per run of refusals; a cast refused with UNIT_NOT_INFRONT / NOT_INFRONT
// is one `facing_refused` line naming the bot layer that started it (`BotCastSiteScope`).
//
// The controller: a bot in combat with a victim (or a current cast whose target must be in front)
// keeps that target in front. Standing, it is re-faced on the server each tick and observers get a
// facing-only spline when the facing moved more than `BOT_COMBAT_FACING_PACKET_DEG` since the last one
// (never while a cast runs: the spline's MOVEMENTFLAG_FORWARD would read as moving to the cast's
// update). Moving with the target within 90 degrees of its heading, it holds UNIT_STATE_FOCUSING
// (`Unit::UpdateSplinePosition` then keeps the server facing) and is re-faced each tick - the chase's
// own spline already carries `SetFacing(target)` for observers. Moving away (more than 90 degrees)
// while it swings at the victim in melee reach or holds a facing cast on it, it neither backpedals nor
// turns away: the move keeps its own path and the bot faces the bearing +/- 50 degrees, turned toward
// the move (the victim inside the swing's 120-degree arc, the move as sideways as that allows); the
// running spline is re-launched over its own points with that facing angle for observers. Moving away
// with neither, it faces its path, as a player turns and runs. A crowd-controlled bot
// (UNIT_STATE_LOST_CONTROL) is released and its swing episodes and refusals carry `crowd_control`.
// While a cast's facing hold runs, the hold owns the focus.
//
// The observer packet is a zero-length `MoveSplineInit` with a facing angle (what
// `Unit::SetFacingToPoint` launches), not `MotionMaster::MoveFace`: that adds an
// `ImmediateMovementGenerator` whose `DirectAdd` deactivates the active chase (re-initialised on the
// next motion update, dropping its target position and path), and not SMSG_MOVE_UPDATE: a bot has no
// client, so its `m_movementInfo` position and time are not kept and would place it wrongly.
// ---------------------------------------------------------------------------------------------

namespace
{
    thread_local BotCastSite tlCastSite = BotCastSite::Other;
    constexpr float BOT_COMBAT_FACING_PACKET_DEG = 10.0f;   // observer packet tolerance
    constexpr float BOT_COMBAT_FACING_MAX_DIST = 60.0f;     // a target further off is not faced
    // The victim off the facing a backward move in melee reach is faced at: inside the swing's 120-degree
    // arc (`Unit::getAutoAttackError`'s HasInArc(2pi/3), +/-60) and a facing cast's 180 (+/-90).
    constexpr float BOT_SIDE_FACING_DEG = 50.0f;

    bool StrikesAheadOfCaster(SpellInfo const* info)
    {
        if (!info)
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
            for (Targets target : { effect.TargetA.GetTarget(), effect.TargetB.GetTarget() })
                switch (target)
                {
                    case TARGET_UNIT_CONE_ENEMY_24:
                    case TARGET_UNIT_CONE_180_DEG_ENEMY:
                    case TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY:
                    case TARGET_UNIT_RECT_CASTER_ENEMY:
                    case TARGET_UNIT_RECT_CASTER:
                        return true;
                    default:
                        break;
                }
        return false;
    }

    // A channel whose periodic strike hits the area in front of the caster: the channel's own effects, the spell its
    // periodic trigger effect names, or the tick a spell script casts each period instead (Void Ray 473728 casts
    // 1213649, or 1214595 in Void Metamorphosis, at a rectangle ahead of the demon hunter).
    bool ChannelsFrontStrike(Unit const* caster)
    {
        Spell const* const channel = caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!channel || channel->getState() != SPELL_STATE_CHANNELING)
            return false;
        SpellInfo const* const info = channel->GetSpellInfo();
        if (StrikesAheadOfCaster(info))
            return true;
        Difficulty const difficulty = caster->GetMap()->GetDifficultyID();
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) && effect.TriggerSpell
                && StrikesAheadOfCaster(sSpellMgr->GetSpellInfo(effect.TriggerSpell, difficulty)))
                return true;
        static constexpr std::pair<uint32, uint32> ScriptedTicks[] = { { 473728, 1213649 } };
        for (auto const& [channelId, tickId] : ScriptedTicks)
            if (info->Id == channelId && StrikesAheadOfCaster(sSpellMgr->GetSpellInfo(tickId, difficulty)))
                return true;
        return false;
    }

    char const* BotCastSiteName(BotCastSite site)
    {
        switch (site)
        {
            case BotCastSite::Rotation:  return "rotation";
            case BotCastSite::Quest:     return "quest";
            case BotCastSite::Dungeon:   return "dungeon";
            case BotCastSite::Resurrect: return "resurrect";
            case BotCastSite::Assist:    return "assist";
            default:                     return "other";
        }
    }

    uint32 UnitStateMask(Unit const* unit)
    {
        uint32 mask = 0;
        for (uint32 bit = 0; bit < 32; ++bit)
            if (unit->HasUnitState(1u << bit))
                mask |= 1u << bit;
        return mask;
    }

    BotAI* BotAIOfPlayerUnit(Unit const* unit)
    {
        if (!unit || unit->GetTypeId() != TYPEID_PLAYER)
            return nullptr;
        Player const* const bot = unit->ToPlayer();
        if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
            return nullptr;
        return dynamic_cast<BotAI*>(const_cast<Player*>(bot)->GetAI());
    }
}

BotCastSiteScope::BotCastSiteScope(BotCastSite site) : _prev(tlCastSite) { tlCastSite = site; }
BotCastSiteScope::~BotCastSiteScope() { tlCastSite = _prev; }
BotCastSite BotCastSiteScope::Current() { return tlCastSite; }

void BotAI::NoteCastPrepared(Spell const* spell)
{
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai)
        return;
    BotCastSite const site = BotCastSiteScope::Current();
    // A client stands (CMSG_STAND_STATE_CHANGE) before it casts from a seat; a bot has no client, so
    // stand here, ahead of cast(), so the Standing-interrupt food aura ends and procs (not while sitting) fire.
    if (!spell->IsTriggered() && !spell->GetSpellInfo()->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_SITTING) && !ai->me->IsStandState())
    {
        uint32 const before = uint32(ai->me->GetStandState());
        ai->me->SetStandState(UNIT_STAND_STATE_STAND);
        BotEvent("Combat", "rotation", "stand").Bot(ai->me).UInt("spell", spell->GetSpellInfo()->Id)
            .UInt("stand_before", before).Str("site", BotCastSiteName(site)).Emit();
    }
    if (spell->GetCurrentContainer() == CURRENT_AUTOREPEAT_SPELL || spell->IsAutoRepeat())
    {
        // The repeats `Unit::_UpdateAutoRepeatSpell` prepares run outside any scope: keep the starter's.
        if (site != BotCastSite::Other)
            ai->_autoRepeatSite = site;
    }
    else
    {
        ai->_castSiteCastId = spell->m_castId;
        ai->_castSite = site;
    }
    if (!spell->IsTriggered())
        ai->NoteWalkCast(spell->GetSpellInfo()->Id);
    if (ai->_groupOrderSpell && spell->GetSpellInfo()->Id == ai->_groupOrderSpell && !spell->IsTriggered())
        ai->_groupOrderCastId = spell->m_castId;
    if (spell->GetCastTime() > 0)
        NoteFacingCastStart(spell);
}

void BotAI::SetGroupCooldownOrder(uint32 spellId)
{
    if (_groupOrderSpell == spellId)
        return;
    _groupOrderSpell = spellId;
    _groupOrderCastId.Clear();
}

void BotAI::NoteGroupCooldownHit(WorldObject const* caster, ObjectGuid castId, ObjectGuid originalCastId, uint32 spellId, Unit const* target)
{
    if (!caster || !target || caster->GetTypeId() != TYPEID_PLAYER)
        return;
    Player* const bot = const_cast<Player*>(caster->ToPlayer());
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    if (!ai || !ai->_groupOrderSpell)
        return;
    bool const ours = spellId == ai->_groupOrderSpell
        || (!ai->_groupOrderCastId.IsEmpty() && (castId == ai->_groupOrderCastId || originalCastId == ai->_groupOrderCastId));
    if (ours)
        sBotRotationMgr->NoteGroupCooldownOutcome(bot, target);
}

void BotAI::NoteExternalHit(WorldObject const* caster, uint32 spellId, Unit const* target)
{
    if (!caster || !target || caster->GetTypeId() != TYPEID_PLAYER)
        return;
    Player* const bot = const_cast<Player*>(caster->ToPlayer());
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    if (!ai || !ai->_externalOrderSpell || ai->_externalOrderSpell != spellId)
        return;
    sBotRotationMgr->NoteExternalOutcome(bot, spellId, target);
}

void BotAI::NoteFacingRefusal(Spell const* spell, uint32 result, char const* phase)
{
    if (result != SPELL_FAILED_UNIT_NOT_INFRONT && result != SPELL_FAILED_NOT_INFRONT)
        return;
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai)
        return;
    Player* const bot = ai->me;
    BotCastSite site = BotCastSiteScope::Current();
    if (!strcmp(phase, "autorepeat") || (site == BotCastSite::Other && spell->IsAutoRepeat()))
        site = ai->_autoRepeatSite;
    else if (!strcmp(phase, "end"))
        site = ai->_castSiteCastId == spell->m_castId ? ai->_castSite : BotCastSite::Other;
    Unit* const target = spell->m_targets.GetUnitTarget();
    float const angleDeg = target && target != bot ? AngleOffDeg(bot->GetAbsoluteAngle(target), bot->GetOrientation()) : -1.0f;
    bool const moving = bot->isMoving() || !bot->movespline->Finalized();
    uint32 const motion = uint32(bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE));
    char const* const resultName = result == SPELL_FAILED_UNIT_NOT_INFRONT ? "UNIT_NOT_INFRONT" : "NOT_INFRONT";
    // Crowd control (stunned, feared, confused, charmed, a jump or charge carrying the bot) takes the
    // facing out of the bot's hands: its own outcome, never counted with the controller's.
    bool const cc = bot->HasUnitState(UNIT_STATE_LOST_CONTROL);
    TC_LOG_INFO("bots", "Bot '{}' facing_refused: outcome {} cc {} spell {} result {} phase {} site {} target '{}' entry {} angle_deg {:.0f} distance {:.1f} moving {} motion {} focusing {} face_hold {} controller {} side_facing {} class {} spec {} unit_state 0x{:X}",
        bot->GetName(), cc ? "crowd_control" : "refused", cc ? 1 : 0, spell->GetSpellInfo()->Id, resultName, phase, BotCastSiteName(site), target ? target->GetName() : std::string("-"),
        target ? target->GetEntry() : 0, angleDeg, target ? bot->GetDistance(target) : -1.0f, moving ? 1 : 0, motion,
        bot->HasUnitState(UNIT_STATE_FOCUSING) ? 1 : 0, ai->_faceHold.Active ? 1 : 0, ai->_combatFacing.Engaged ? 1 : 0, ai->_sideFacing.Active ? 1 : 0,
        uint32(bot->GetClass()), uint32(bot->GetPrimarySpecialization()), UnitStateMask(bot));
    BotEvent("Combat", "facing", "cast_refused").Bot(bot).UInt("spell", spell->GetSpellInfo()->Id).Str("result", resultName)
        .Str("outcome", cc ? "crowd_control" : "refused").Bool("cc", cc).UInt("unit_state", UnitStateMask(bot))
        .Str("phase", phase).Str("site", BotCastSiteName(site)).Str("target", target ? target->GetName() : std::string("-"))
        .UInt("entry", target ? target->GetEntry() : 0).Real("angle_deg", angleDeg).Bool("moving", moving).UInt("motion", motion)
        .Bool("controller", ai->_combatFacing.Engaged).UInt("spec", uint32(bot->GetPrimarySpecialization())).Emit();
}

void BotAI::FaceForAction(Player* bot, WorldObject const* target)
{
    if (!bot || !target || target == bot)
        return;
    if (bot->HasUnitState(UNIT_STATE_LOST_CONTROL | UNIT_STATE_ROTATING))
        return;
    if (BotAI* const ai = BotAIOfPlayerUnit(bot))
    {
        // Held cast keeps its own target in front; nothing else turns the bot off it.
        if (ai->_faceHold.Active && ai->_faceHold.Target != target->GetGUID())
            return;
        float orientation = 0.0f;
        if (!ai->CleaveFacing(target, orientation))
            orientation = bot->GetAbsoluteAngle(target);
        bot->SetOrientation(orientation);
        return;
    }
    bot->SetInFront(target);
}

bool BotAI::CleaveFacing(WorldObject const* target, float& orientation) const
{
    // A frontal cleave's cone (Crash Lightning, Cleave: 120 degrees) and the melee swing's arc (Unit::GetAttackSwingError:
    // 120 degrees) are equal; the pair is faced between when its two bearings fit inside them with this margin.
    constexpr float CleaveConeRad = 2.0f * float(M_PI) / 3.0f;
    constexpr float CleaveConeMarginRad = 0.1f;
    constexpr uint32 CleaveFacingFreshMs = 1500;
    constexpr float CleaveFacingSpotYd = 4.0f;

    if (!_cleaveSpot.Has || !_cleaveSpot.InPlaceMs || getMSTimeDiff(_cleaveSpot.InPlaceMs, getMSTime()) > CleaveFacingFreshMs)
        return false;
    if (target->GetGUID() != _cleaveSpot.Target && target->GetGUID() != _cleaveSpot.Other)
        return false;
    if (me->GetExactDist2d(_cleaveSpot.X, _cleaveSpot.Y) > CleaveFacingSpotYd)
        return false;
    Unit const* const first = ObjectAccessor::GetUnit(*me, _cleaveSpot.Target);
    Unit const* const second = ObjectAccessor::GetUnit(*me, _cleaveSpot.Other);
    if (!first || !second || !first->IsAlive() || !second->IsAlive())
        return false;
    float const a = me->GetAbsoluteAngle(first);
    float const between = Position::NormalizeOrientation(me->GetAbsoluteAngle(second) - a + float(M_PI)) - float(M_PI);
    if (std::fabs(between) > CleaveConeRad - 2.0f * CleaveConeMarginRad)
        return false;
    orientation = Position::NormalizeOrientation(a + between * 0.5f);
    return true;
}

void BotAI::NoteKnockback(Unit* unit, float destX, float destY, float destZ, uint32 flightMs)
{
    BotAI* const ai = BotAIOfPlayerUnit(unit);
    if (!ai)
        return;
    uint32 const now = getMSTime();
    ai->_knockback = { true, false, now + flightMs + 150, now + 2000, destX, destY, destZ };
}

void BotAI::NoteSwingResult(Unit* attacker, uint8 attType, int32 err)
{
    BotAI* const ai = BotAIOfPlayerUnit(attacker);
    if (!ai)
        return;
    Player* const bot = ai->me;
    Unit* const victim = bot->GetVictim();
    SwingFacing& ep = ai->_swingFacing;
    bool const cc = bot->HasUnitState(UNIT_STATE_LOST_CONTROL);
    if (ep.Active && (!victim || victim->GetGUID() != ep.Victim))
        ai->EndSwingFacing("victim_change");
    // A crowd-control edge closes the episode: a CC span never merges with a span outside it.
    if (ep.Active && ep.CrowdControl != cc)
        ai->EndSwingFacing("cc_edge");
    if (err < 0)
    {
        if (ep.Active)
            ai->EndSwingFacing("accepted");
        return;
    }
    if (err != int32(AttackSwingErr::BadFacing) || !victim)
        return;
    float const angleDeg = AngleOffDeg(bot->GetAbsoluteAngle(victim), bot->GetOrientation());
    if (!ep.Active)
    {
        ep = SwingFacing();
        ep.Active = true;
        ep.Victim = victim->GetGUID();
        ep.VictimName = victim->GetName();
        ep.Entry = victim->GetEntry();
        ep.StartMs = getMSTime();
        ep.AngleDeg = angleDeg;
        ep.Moving = bot->isMoving() || !bot->movespline->Finalized();
        MotionMaster* const motion = bot->GetMotionMaster();
        ep.Motion = uint32(motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE));
        ep.Behind = ai->_meleeChaseBehind && ai->_meleeChaseGenerator
            && static_cast<MovementGenerator const*>(ai->_meleeChaseGenerator) == motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
        ep.Controller = ai->_combatFacing.Engaged;
        ep.UnitState = UnitStateMask(bot);
        ep.CrowdControl = cc;
    }
    ++ep.Refused;
    if (attType == OFF_ATTACK)
        ++ep.OffHand;
    if (angleDeg > ep.MaxAngleDeg)
        ep.MaxAngleDeg = angleDeg;
}

void BotAI::EndSwingFacing(char const* outcome)
{
    if (!_swingFacing.Active)
        return;
    SwingFacing const ep = _swingFacing;
    _swingFacing.Active = false;
    uint32 const durationMs = getMSTimeDiff(ep.StartMs, getMSTime());
    // An episode opened under crowd control is crowd control whatever closed it (`ended` says what).
    char const* const ended = outcome;
    if (ep.CrowdControl)
        outcome = "crowd_control";
    TC_LOG_INFO("bots", "Bot '{}' swing_bad_facing: target '{}' entry {} angle_deg {:.0f} max_angle_deg {:.0f} duration_ms {} refused {} off_hand {} moving {} motion {} melee_behind {} controller {} outcome {} ended {} cc {} side_facing {} class {} spec {} unit_state 0x{:X}",
        me->GetName(), ep.VictimName, ep.Entry, ep.AngleDeg, ep.MaxAngleDeg, durationMs, ep.Refused, ep.OffHand, ep.Moving ? 1 : 0,
        ep.Motion, ep.Behind ? 1 : 0, ep.Controller ? 1 : 0, outcome, ended, ep.CrowdControl ? 1 : 0, _sideFacing.Active ? 1 : 0,
        uint32(me->GetClass()), uint32(me->GetPrimarySpecialization()), ep.UnitState);
    BotEvent("Combat", "facing", "swing_bad_facing").Bot(me).Str("target", ep.VictimName).UInt("entry", ep.Entry)
        .Real("angle_deg", ep.AngleDeg).Real("max_angle_deg", ep.MaxAngleDeg).UInt("duration_ms", durationMs).UInt("refused", ep.Refused)
        .UInt("off_hand", ep.OffHand).Bool("moving", ep.Moving).UInt("motion", ep.Motion).Bool("melee_behind", ep.Behind)
        .Bool("controller", ep.Controller).Str("outcome", outcome).Str("ended", ended).Bool("cc", ep.CrowdControl).UInt("unit_state", ep.UnitState)
        .UInt("spec", uint32(me->GetPrimarySpecialization())).Emit();
}

void BotAI::SendFacingToObservers(float angle)
{
    Movement::MoveSplineInit init(me);
    init.MoveTo(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), false);
    if (me->GetTransport())
        init.DisableTransportPathTransformations();
    init.SetFacing(angle);
    init.Launch();
}

void BotAI::ReleaseCombatFacing(char const* why)
{
    EndSideFacing(why);
    if (_combatFacing.Focusing)
    {
        // Hold may have taken the state over meanwhile: it keeps it.
        if (!_faceHold.Active)
            me->ClearUnitState(UNIT_STATE_FOCUSING);
        _combatFacing.Focusing = false;
    }
    if (!_combatFacing.Engaged)
        return;
    CombatFacing const cf = _combatFacing;
    _combatFacing = CombatFacing();
    TC_LOG_INFO("bots", "Bot '{}' combat_facing_end: why {} held_ms {} packets {} skipped_casting {} stationary_ticks {} forward_ticks {} yields {} side_facings {} hold_ticks {} front_strike_ticks {} targets {} class {} spec {} unit_state 0x{:X}",
        me->GetName(), why, getMSTimeDiff(cf.StartMs, getMSTime()), cf.Packets, cf.SkippedCasting, cf.StationaryTicks, cf.ForwardTicks,
        cf.Yields, cf.SideFacings, cf.HoldTicks, cf.FrontStrikeTicks, cf.Targets, uint32(me->GetClass()), uint32(me->GetPrimarySpecialization()), UnitStateMask(me));
    BotEvent("Combat", "facing", "controller_end").Bot(me).Str("why", why).UInt("held_ms", getMSTimeDiff(cf.StartMs, getMSTime()))
        .UInt("packets", cf.Packets).UInt("skipped_casting", cf.SkippedCasting).UInt("stationary_ticks", cf.StationaryTicks)
        .UInt("forward_ticks", cf.ForwardTicks).UInt("yields", cf.Yields).UInt("side_facings", cf.SideFacings).UInt("hold_ticks", cf.HoldTicks).UInt("front_strike_ticks", cf.FrontStrikeTicks).UInt("targets", cf.Targets)
        .UInt("spec", uint32(me->GetPrimarySpecialization())).Emit();
}

void BotAI::UpdateCombatFacing()
{
    // A crowd-control edge closes an open swing episode between swing checks too.
    if (_swingFacing.Active && _swingFacing.CrowdControl != me->HasUnitState(UNIT_STATE_LOST_CONTROL))
        EndSwingFacing("cc_edge");

    char const* why = nullptr;
    Unit* target = nullptr;
    if (!me->IsInWorld())
        why = "not_in_world";
    else if (!me->IsAlive())
        why = "death";
    else if (!me->IsInCombat())
        why = "combat_end";
    else if (sConfigMgr->GetIntDefault("Bot.Combat.FacingController", 1, true) <= 0)
        why = "off";
    else if (me->IsBeingTeleported())
        why = "teleport";
    else if (me->HasUnitState(UNIT_STATE_LOST_CONTROL))
        why = "lost_control";
    else if (me->GetVehicle())
        why = "vehicle";
    else if (me->IsInFlight() || me->HasUnitState(UNIT_STATE_IN_FLIGHT))
        why = "flight";
    else
    {
        target = me->GetVictim();
        if (!target)
        {
            for (CurrentSpellTypes slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
                if (Spell const* const spell = me->GetCurrentSpell(slot))
                    if (spell->GetSpellInfo()->FacingCasterFlags & SPELL_FACING_FLAG_INFRONT)
                        if ((target = spell->m_targets.GetUnitTarget()))
                            break;
        }
        if (!target)
            why = "no_target";
        else if (target == me || !target->IsInWorld() || target->GetMap() != me->GetMap() || !target->IsAlive()
            || me->GetExactDist2d(target) > BOT_COMBAT_FACING_MAX_DIST)
            why = "target_gone";
    }

    // A swing episode open at the combat's end (or the bot's death, a teleport) ends with it.
    if (_swingFacing.Active && (!me->IsInWorld() || !me->IsAlive() || !me->IsInCombat()))
        EndSwingFacing("combat_end");

    if (why)
    {
        ReleaseCombatFacing(why);
        return;
    }

    if (!_combatFacing.Engaged)
    {
        _combatFacing = CombatFacing();
        _combatFacing.Engaged = true;
        _combatFacing.StartMs = getMSTime();
        _combatFacing.Target = target->GetGUID();
    }
    else if (_combatFacing.Target != target->GetGUID())
    {
        _combatFacing.Target = target->GetGUID();
        ++_combatFacing.Targets;
    }

    // Held cast owns the facing and the focus until it ends.
    if (_faceHold.Active)
    {
        EndSideFacing("face_hold");
        _combatFacing.Focusing = false;
        _combatFacing.SentAngle = -100.0f;
        ++_combatFacing.HoldTicks;
        return;
    }

    float const bearing = me->GetAbsoluteAngle(target);

    // A channel that strikes ahead of the bot keeps the target dead ahead for the whole channel, standing or moving:
    // a move turns the bot along its path (`Unit::UpdateSplinePosition`) and the strike off the target.
    if (target == me->GetVictim() && ChannelsFrontStrike(me))
    {
        EndSideFacing("front_strike");
        if (!me->HasUnitState(UNIT_STATE_FOCUSING))
        {
            me->AddUnitState(UNIT_STATE_FOCUSING);
            _combatFacing.Focusing = true;
        }
        _combatFacing.Yielding = false;
        _combatFacing.SentAngle = -100.0f;
        ++_combatFacing.FrontStrikeTicks;
        me->SetOrientation(bearing);
        return;
    }

    float heading = -1.0f;
    {
        Movement::MoveSpline const* const spline = me->movespline.get();
        if (spline && spline->Initialized() && !spline->Finalized() && !spline->onTransport)
        {
            G3D::Vector3 const& dest = spline->FinalDestination();
            if (me->GetExactDist2d(dest.x, dest.y) >= 0.2f)
                heading = AngleOffDeg(spline->ComputePosition().orientation, bearing);
        }
    }

    if (heading < 0.0f)
    {
        EndSideFacing("stopped");
        // Standing: no spline turns the bot, so no focus is needed (and a held focus would stop the
        // chase from backing a ranged bot off - `ChaseMovementGenerator::Update`).
        if (_combatFacing.Focusing)
        {
            me->ClearUnitState(UNIT_STATE_FOCUSING);
            _combatFacing.Focusing = false;
        }
        _combatFacing.Yielding = false;
        ++_combatFacing.StationaryTicks;
        if (me->HasUnitState(UNIT_STATE_ROTATING | UNIT_STATE_FOCUSING))
            return;
        me->SetOrientation(bearing);
        if (_combatFacing.SentAngle < -10.0f || AngleOffDeg(bearing, _combatFacing.SentAngle) > BOT_COMBAT_FACING_PACKET_DEG)
        {
            if (me->HasUnitState(UNIT_STATE_CASTING) || me->GetCurrentSpell(CURRENT_GENERIC_SPELL) || me->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
                ++_combatFacing.SkippedCasting;
            else
            {
                SendFacingToObservers(bearing);
                _combatFacing.SentAngle = bearing;
                ++_combatFacing.Packets;
            }
        }
        return;
    }

    _combatFacing.SentAngle = -100.0f;
    if (heading <= 90.0f)
    {
        EndSideFacing("forward");
        if (!me->HasUnitState(UNIT_STATE_FOCUSING))
        {
            me->AddUnitState(UNIT_STATE_FOCUSING);
            _combatFacing.Focusing = true;
        }
        _combatFacing.Yielding = false;
        ++_combatFacing.ForwardTicks;
        me->SetOrientation(bearing);
        return;
    }

    // A backward move. What needs the target in front through it: the swing at the victim in melee
    // reach, or a facing cast pending on it (a channel, an autorepeat shot; a held cast-time
    // spell returned above).
    bool const swing = target == me->GetVictim() && me->HasUnitState(UNIT_STATE_MELEE_ATTACKING) && me->IsWithinMeleeRange(target);
    bool cast = false;
    if (!swing)
        for (CurrentSpellTypes slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL, CURRENT_AUTOREPEAT_SPELL })
            if (Spell const* const spell = me->GetCurrentSpell(slot))
                if ((spell->GetSpellInfo()->FacingCasterFlags & SPELL_FACING_FLAG_INFRONT) && spell->m_targets.GetUnitTarget() == target)
                {
                    cast = true;
                    break;
                }

    if (swing || cast)
    {
        // No backpedal and no turning away: the path stays the move's own (movement and facing are
        // independent), and the bot faces the bearing +/- `BOT_SIDE_FACING_DEG`, turned toward the
        // move, so the move runs as sideways to its facing as the arc allows (a player strafing).
        float const move = me->movespline->ComputePosition().orientation;
        float d = Position::NormalizeOrientation(move - bearing);
        if (d > float(M_PI))
            d -= 2.0f * float(M_PI);
        float const facing = Position::NormalizeOrientation(bearing + (d >= 0.0f ? 1.0f : -1.0f) * BOT_SIDE_FACING_DEG * float(M_PI) / 180.0f);
        float const victimOff = AngleOffDeg(bearing, facing);
        float const moveOff = AngleOffDeg(move, facing);
        if (!me->HasUnitState(UNIT_STATE_FOCUSING))
        {
            me->AddUnitState(UNIT_STATE_FOCUSING);
            _combatFacing.Focusing = true;
        }
        _combatFacing.Yielding = false;
        me->SetOrientation(facing);

        SideFacing& sf = _sideFacing;
        if (sf.Active && sf.Target != target->GetGUID())
            EndSideFacing("target_change");
        if (!sf.Active)
        {
            MotionMaster* const motion = me->GetMotionMaster();
            MovementGeneratorType const type = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
            sf = SideFacing();
            sf.Active = true;
            sf.Target = target->GetGUID();
            sf.StartMs = getMSTime();
            sf.For = swing ? "swing" : "cast";
            sf.Reason = type == CHASE_MOTION_TYPE ? "chase" : ((_tankStepActive && type == POINT_MOTION_TYPE) ? "tank_step" : "other");
            sf.Behind = type == CHASE_MOTION_TYPE && _meleeChaseBehind && _meleeChaseGenerator
                && static_cast<MovementGenerator const*>(_meleeChaseGenerator) == motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
            sf.VictimOffDeg = victimOff;
            sf.MoveOffDeg = moveOff;
            sf.UnitState = UnitStateMask(me);
            ++_combatFacing.SideFacings;
        }
        ++sf.Ticks;
        sf.MaxVictimOffDeg = std::max(sf.MaxVictimOffDeg, victimOff);
        sf.MinMoveOffDeg = std::min(sf.MinMoveOffDeg, moveOff);
        sf.MaxMoveOffDeg = std::max(sf.MaxMoveOffDeg, moveOff);

        // Observers: the running spline faces the target or its path. It is re-launched over its own
        // remaining points with the side facing - a new spline from the generator (a chase re-path)
        // or a facing more than `BOT_COMBAT_FACING_PACKET_DEG` off the last one sent.
        if (sf.SplineId != me->movespline->GetId() || sf.SentAngle < -10.0f || AngleOffDeg(facing, sf.SentAngle) > BOT_COMBAT_FACING_PACKET_DEG)
            if (RelaunchSplineWithFacing(facing))
            {
                sf.SplineId = me->movespline->GetId();
                sf.SentAngle = facing;
                ++sf.Relaunches;
            }
        return;
    }
    EndSideFacing("no_swing");

    // A backward move with no swing in reach and no facing cast pending (a ranged bot kiting, a melee
    // bot running to a new target): the bot faces its path, as a player turns and runs.
    if (_combatFacing.Focusing)
    {
        me->ClearUnitState(UNIT_STATE_FOCUSING);
        _combatFacing.Focusing = false;
        me->SetOrientation(me->movespline->ComputePosition().orientation);
    }
    if (!_combatFacing.Yielding)
    {
        _combatFacing.Yielding = true;
        ++_combatFacing.Yields;
    }
}

void BotAI::NoteSplineLift()
{
    if (!sBotEventLog->Enabled())
        return;
    float const z = me->GetPositionZ();
    Movement::MoveSpline const* const spline = me->movespline.get();
    MovementGeneratorType const type = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    bool const live = spline && spline->Initialized() && !spline->Finalized() && !spline->onTransport;
    if (_liftDiag.Has && me->GetMapId() == _liftDiag.Map && std::fabs(z - _liftDiag.Z) > 1.5f
        && std::hypot(me->GetPositionX() - _liftDiag.X, me->GetPositionY() - _liftDiag.Y) < 10.0f)
        BotEvent("Movement", "z", "jump").Bot(me).Real("from_x", _liftDiag.X).Real("from_y", _liftDiag.Y).Real("from_z", _liftDiag.Z)
            .Real("dz", z - _liftDiag.Z).UInt("motion", uint32(type)).Bool("spline", live).UInt("spline_id", live ? spline->GetId() : 0)
            .Bool("tank_step", _tankStepActive).Bool("falling", me->IsFalling()).Emit();
    _liftDiag.Has = true;
    _liftDiag.Map = me->GetMapId();
    _liftDiag.X = me->GetPositionX();
    _liftDiag.Y = me->GetPositionY();
    _liftDiag.Z = z;
}

void BotAI::NoteLedgeDrop(uint32 now)
{
    float const x = me->GetPositionX(), y = me->GetPositionY(), z = me->GetPositionZ();
    uint32 const map = me->GetMapId();
    if (_drop.Has && (map != _drop.Map || getMSTimeDiff(_drop.Ms, now) > BOT_CLIMB_DROP_WINDOW_MS || z >= _drop.FromZ - 0.5f))
    {
        _drop.Has = false;
        _drop.Before.clear();
    }
    std::vector<DropPoint>& trail = _drop.Trail;
    if (!me->IsAlive() || me->GetTransport() || me->IsFlying() || me->IsInWater() || map != _drop.TrailMap)
    {
        trail.clear();
        _drop.TrailMap = map;
        _drop.LastSet = false;
        return;
    }
    while (!trail.empty() && getMSTimeDiff(trail.front().Ms, now) > BOT_CLIMB_TRAIL_MS)
        trail.erase(trail.begin());
    if (!trail.empty() && std::hypot(x - trail.back().X, y - trail.back().Y) > BOT_CLIMB_TRAIL_JUMP_YD)
        trail.clear();

    // A fall under a recent point near by; never the climb's own jump.
    if (!_drop.UntilMs)
    {
        float top = -1.0e9f;
        for (DropPoint const& p : trail)
            if (getMSTimeDiff(p.Ms, now) <= BOT_CLIMB_DROP_RECENT_MS && std::hypot(x - p.X, y - p.Y) <= BOT_CLIMB_DROP_RUN_YD)
                top = std::max(top, p.Z);
        // The z of the last update, however far the member went in it (a spline step, a knockback, a near teleport).
        if (_drop.LastSet && _drop.LastMap == map && std::hypot(x - _drop.LastX, y - _drop.LastY) <= BOT_CLIMB_TRAIL_JUMP_YD)
            top = std::max(top, _drop.LastZ);
        if (top - z > BOT_CLIMB_DROP_Z_YD)
        {
            _drop.Has = true;
            _drop.Used = false;
            _drop.Map = map;
            _drop.Ms = now ? now : 1;
            _drop.X = x;
            _drop.Y = y;
            _drop.Z = z;
            _drop.FromZ = top;
            _drop.Before = trail;
            trail.clear();
        }
    }

    if (trail.empty() || std::hypot(x - trail.back().X, y - trail.back().Y) >= BOT_CLIMB_TRAIL_STEP_YD
        || std::fabs(z - trail.back().Z) >= BOT_CLIMB_TRAIL_STEP_Z_YD)
    {
        trail.push_back({ x, y, z, now });
        if (trail.size() > BOT_CLIMB_TRAIL_POINTS)
            trail.erase(trail.begin());
    }
    _drop.LastSet = true;
    _drop.LastMap = map;
    _drop.LastX = x;
    _drop.LastY = y;
    _drop.LastZ = z;
}

bool BotAI::TryClimbBack(Player* anchor, float ax, float ay, float az, uint32 now)
{
    if (!_drop.Has || _drop.Used || _drop.Map != me->GetMapId() || getMSTimeDiff(_drop.Ms, now) > BOT_CLIMB_DROP_WINDOW_MS)
        return false;
    _drop.Used = true;

    Map* const map = me->GetMap();
    PhaseShift const& phase = me->GetPhaseShift();
    float const mz = me->GetPositionZ();
    std::map<std::string, uint32> fails;
    uint32 tested = 0, paths = 0, pickType = 0;
    bool found = false;
    float px = 0.0f, py = 0.0f, pz = 0.0f, pickGround = 0.0f;
    for (auto it = _drop.Before.rbegin(); it != _drop.Before.rend() && !found; ++it)
    {
        DropPoint const& p = *it;
        ++tested;
        if (p.Z < mz + BOT_CLIMB_RISE_YD)
        {
            ++fails["low"];
            continue;
        }
        if (std::hypot(p.X - _drop.X, p.Y - _drop.Y) < BOT_CLIMB_NOT_DROP_YD)
        {
            ++fails["drop_xy"];
            continue;
        }
        if (me->GetExactDist2d(p.X, p.Y) > BOT_CLIMB_MAX_YD)
        {
            ++fails["far"];
            continue;
        }
        BotSteer::PolyHit const poly = BotSteer::NearestPoly(BotSteer::NavQuery(map, phase, p.X, p.Y), p.X, p.Y, p.Z, { 0.5f }, 1.0f);
        if (!poly.Found || std::fabs(poly.Z - p.Z) > BOT_CLIMB_GROUND_YD)
        {
            ++fails["mesh"];
            continue;
        }
        float const ground = map->GetHeight(phase, poly.X, poly.Y, poly.Z + 2.0f, true, 10.0f);
        if (!(ground > INVALID_HEIGHT) || std::fabs(ground - poly.Z) > BOT_CLIMB_GROUND_YD)
        {
            ++fails["ground"];
            continue;
        }
        if (paths >= BOT_CLIMB_PATHS)
        {
            ++fails["path_cap"];
            continue;
        }
        ++paths;
        PathGenerator path(me);
        path.CalculatePath(poly.X, poly.Y, poly.Z, ax, ay, az, false);
        G3D::Vector3 const end = path.GetActualEndPosition();
        bool const longWay = path.GetPolyLength() >= MAX_PATH_LENGTH;
        if (!longWay && (!(path.GetPathType() & PATHFIND_NORMAL) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE))
            || std::fabs(end.z - az) > BOT_STOP_Z_YD))
        {
            ++fails["anchor_path"];
            continue;
        }
        float dx, dy, dz, ddz;
        if (PointsLedgeDrop(path.GetPath(), az, dx, dy, dz, ddz))
        {
            ++fails["path_drop"];
            continue;
        }
        found = true;
        px = poly.X, py = poly.Y, pz = poly.Z, pickGround = ground, pickType = uint32(path.GetPathType());
    }

    std::string why;
    for (auto const& f : fails)
        why += Trinity::StringFormat("{}{}:{}", why.empty() ? "" : ",", f.first, f.second);
    Group const* group = me->GetGroup();
    BotEvent ev("Group", "follow", "climb_back");
    ev.Bot(me);
    GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
    ev.Str("what", found ? "jump" : "none").Str("why", "cut").Str("anchor", anchor->GetName())
        .Real("from_x", me->GetPositionX()).Real("from_y", me->GetPositionY()).Real("from_z", mz)
        .Real("drop_x", _drop.X).Real("drop_y", _drop.Y).Real("drop_from_z", _drop.FromZ).UInt("drop_age_ms", getMSTimeDiff(_drop.Ms, now))
        .UInt("tested", tested).UInt("paths", paths).UInt("trail", uint32(_drop.Before.size())).Str("fails", why);
    if (found)
        ev.Real("to_x", px).Real("to_y", py).Real("to_z", pz).Real("dz", pz - mz).Real("to_ground_z", pickGround)
            .Real("jump_yd", me->GetExactDist2d(px, py)).UInt("anchor_path_type", pickType);
    ev.Emit();
    if (!found)
        return false;

    _drop.ToX = px;
    _drop.ToY = py;
    _drop.ToZ = pz;
    _drop.UntilMs = now + BOT_CLIMB_FLIGHT_MS;
    _stop = FollowStop();
    me->GetMotionMaster()->MoveJump(EVENT_JUMP, Position(px, py, pz, me->GetOrientation()), BOT_CLIMB_JUMP_SPEED, 1.0f);
    return true;
}

bool BotAI::RelaunchSplineWithFacing(float angle)
{
    Movement::MoveSpline const* const spline = me->movespline.get();
    if (!spline || !spline->Initialized() || spline->Finalized() || spline->onTransport || spline->isCyclic()
        || spline->isFalling() || me->GetTransport())
        return false;
    // The spline's own points past the segment the bot is on; `Launch` puts the bot's current
    // position in front of them. No point is added or moved: the path is the generator's.
    auto const& points = spline->_Spline();
    int32 const next = spline->_currentSplineIdx() + 1;
    if (next < points.first() || next > points.last())
        return false;
    Movement::PointsArray path;
    path.emplace_back(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
    for (int32 i = next; i <= points.last(); ++i)
    {
        G3D::Vector3 const& p = points.getPoint(i);
        // `MoveSplineInitArgs::_checkPathLengths` refuses a segment under 0.1 yd.
        G3D::Vector3 const& last = path.back();
        if (std::hypot(p.x - last.x, p.y - last.y) < 0.15f && i != points.last())
            continue;
        path.push_back(p);
    }
    if (path.size() < 2 || std::hypot(path[1].x - path[0].x, path[1].y - path[0].y) < 0.15f)
        return false;
    float const velocity = spline->Velocity();
    Movement::MoveSplineInit init(me);
    init.MovebyPath(path);
    if (velocity > 0.0f)
        init.SetVelocity(velocity);
    init.SetFacing(angle);
    return init.Launch() > 0;
}

void BotAI::EndSideFacing(char const* why)
{
    if (!_sideFacing.Active)
        return;
    SideFacing const sf = _sideFacing;
    _sideFacing = SideFacing();
    uint32 const durationMs = getMSTimeDiff(sf.StartMs, getMSTime());
    TC_LOG_INFO("bots", "Bot '{}' melee_side_facing: reason {} for {} melee_behind {} victim_off_facing_deg {:.0f} move_off_facing_deg {:.0f} max_victim_off_facing_deg {:.0f} move_off_facing_range_deg {:.0f}-{:.0f} duration_ms {} ticks {} relaunches {} end {} class {} spec {} unit_state 0x{:X}",
        me->GetName(), sf.Reason, sf.For, sf.Behind ? 1 : 0, sf.VictimOffDeg, sf.MoveOffDeg, sf.MaxVictimOffDeg, sf.MinMoveOffDeg, sf.MaxMoveOffDeg,
        durationMs, sf.Ticks, sf.Relaunches, why, uint32(me->GetClass()), uint32(me->GetPrimarySpecialization()), sf.UnitState);
    BotEvent("Combat", "facing", "melee_side_facing").Bot(me).Str("reason", sf.Reason).Str("for", sf.For).Bool("melee_behind", sf.Behind)
        .Real("victim_off_facing_deg", sf.VictimOffDeg).Real("move_off_facing_deg", sf.MoveOffDeg).Real("max_victim_off_facing_deg", sf.MaxVictimOffDeg)
        .UInt("duration_ms", durationMs).UInt("relaunches", sf.Relaunches).Str("end", why).UInt("unit_state", sf.UnitState)
        .UInt("spec", uint32(me->GetPrimarySpecialization())).Emit();
}

// The starter pet of a hunter bot that has none (see the caller in the per-update pet block).
void BotAI::TryGrantStarterPet()
{
    if (me->GetClass() != CLASS_HUNTER || !me->IsAlive() || me->IsInCombat() || me->IsMounted() || me->IsInFlight()
        || me->HasAuraType(SPELL_AURA_MOUNTED) || me->GetPet() || !me->HasSpell(883))
        return;

    PetStable const* stable = me->GetPetStable();
    if (stable)
        for (auto const& active : stable->ActivePets)
            if (active)
                return;

    uint8 const race = me->GetRace();
    uint32 spellId = 0;
    int32 entry = 0;
    auto tamedEntry = [](uint32 id) -> int32
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE);
        if (!info)
            return 0;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_CREATE_TAMED_PET))
                return effect.MiscValue;
        return 0;
    };

    // (a) the allied races' own row
    if (PlayerInfo const* info = sObjectMgr->GetPlayerInfo(race, CLASS_HUNTER))
        for (uint32 id : info->castSpells[size_t(PlayerCreateMode::Normal)])
            if (int32 e = tamedEntry(id))
            {
                spellId = id;
                entry = e;
                break;
            }

    // (b) the core races' starter pets (the client's choice of the first tame), (c) Gnome and anything else: the Human one
    if (!spellId)
    {
        switch (race)
        {
            case RACE_HUMAN: spellId = 79597; break;
            case RACE_DWARF: spellId = 79593; break;
            case RACE_NIGHTELF: spellId = 79602; break;
            case RACE_DRAENEI: spellId = 79601; break;
            case RACE_WORGEN: spellId = 79596; break;
            case RACE_ORC: spellId = 79598; break;
            case RACE_UNDEAD_PLAYER: spellId = 79600; break;
            case RACE_TAUREN: spellId = 79603; break;
            case RACE_TROLL: spellId = 79599; break;
            case RACE_BLOODELF: spellId = 79594; break;
            case RACE_GOBLIN: spellId = 79595; break;
            case RACE_PANDAREN_NEUTRAL:
            case RACE_PANDAREN_ALLIANCE:
            case RACE_PANDAREN_HORDE: spellId = 107924; break;
            default: spellId = 79597; break;
        }
        entry = tamedEntry(spellId);
    }

    BotEvent ev("Combat", "rotation", "pet_grant");
    ev.Bot(me).UInt("spell", spellId).Int("entry", entry).UInt("race", race);
    if (!spellId || !entry)
    {
        ev.Str("result", "no_spell").Emit();
        return;
    }

    SpellCastResult const result = me->CastSpell(me, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    ev.Str("result", result == SPELL_CAST_OK ? std::string_view("granted") : std::string_view(EnumUtils::ToConstant(result)));
    if (Pet* const pet = me->GetPet())
        ev.Str("pet", pet->GetName()).UInt("pet_entry", pet->GetEntry());
    ev.Emit();
}

namespace
{
    constexpr uint8 EncounterSkull = 7;
    constexpr uint8 EncounterCross = 6;
    // `EncounterShieldedTankPick`'s icon for an unmarked priority add (no raid icon has this index).
    constexpr uint8 EncounterUnmarkedAdd = 0xFF;
    constexpr float EncounterSearchYards = 150.0f;
    // An add this far above or below the boss's home stands on another floor (fallen under the map): no mark.
    constexpr float EncounterMarkFloorYards = 20.0f;

    // The member that places an encounter's priority marks: the living party tank with the lowest guid on the map, or,
    // with every tank dead, the living member with the lowest guid (the adds still need their marks).
    bool IsEncounterMarker(Player* bot)
    {
        Group* const group = bot->GetGroup();
        if (!group || !bot->IsAlive())
            return false;
        bool const tank = sBotLfgMgr->IsPartyTank(bot);
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap())
                continue;
            bool const memberTank = sBotLfgMgr->IsPartyTank(member);
            if (memberTank && !tank)
                return false;
            if (memberTank == tank && member->GetGUID() < bot->GetGUID())
                return false;
        }
        return true;
    }
}

void BotAI::UpdateEncounterMarks()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterMarks);
    if (!IsEncounterMarker(me))
        return;

    uint32 const now = getMSTime();
    if (_encounterMarkMs && getMSTimeDiff(_encounterMarkMs, now) < 1000)
        return;
    _encounterMarkMs = now ? now : 1;

    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || policy->PriorityAdds.empty())
        return;

    Group* const group = me->GetGroup();
    Position const home = boss->GetHomePosition();

    // The living, fighting adds of the priority entries: list order first, then the nearest the boss's home (a
    // Restless Amani nearest the Soulcoil Well reaches it first).
    struct Candidate
    {
        int Rank;
        float HomeYd;
        Creature* Add;
    };
    // A walking add whose barrier is gone (a broken Restless Amani) stops and fights the players around it: it comes to
    // the raid, where the melee and the area spells hit it beside the boss, and is no mark to chase.
    auto const broken = [policy](Creature const* add)
    {
        return std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), add->GetEntry()) != policy->SpreadAdds.end()
            && add->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB).empty();
    };
    // A boss whose shield comes from adds (Tether of Awakening from the Echoes of Jawae) still takes damage until the
    // shield lands: the raid keeps on the boss until then, and only the walking adds are marks meanwhile.
    bool const bossBeforeShield = policy->BossShieldAura && boss->IsAlive() && !boss->HasAura(policy->BossShieldAura)
        && me->IsValidAttackTarget(boss);
    auto const walking = [policy](Creature const* add)
    {
        return std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), add->GetEntry()) != policy->SpreadAdds.end();
    };
    std::vector<Candidate> adds;
    uint32 heldForShield = 0;
    for (std::size_t rank = 0; rank < policy->PriorityAdds.size(); ++rank)
    {
        std::list<Creature*> found;
        BotPerf::Timed(BotPerf::Id::EncounterEntryScan, [&] { me->GetCreatureListWithEntryInGrid(found, policy->PriorityAdds[rank], EncounterSearchYards); });
        for (Creature* add : found)
            if (add->IsAlive() && add->IsInCombat() && me->IsValidAttackTarget(add) && !broken(add)
                && std::fabs(add->GetPositionZ() - home.GetPositionZ()) <= EncounterMarkFloorYards && BotEncounter::OnArenaFloor(add))
            {
                if (bossBeforeShield && !walking(add))
                {
                    ++heldForShield;
                    continue;
                }
                adds.push_back({ int(rank), add->GetExactDist(home), add });
            }
    }
    // The held adds' marks go back to the boss.
    if (heldForShield && adds.empty())
    {
        for (uint8 icon : { EncounterSkull, EncounterCross })
            if (Unit* const holder = ObjectAccessor::GetUnit(*me, group->GetTargetIcon(icon)); holder && holder != boss
                && holder->IsCreature() && !walking(holder->ToCreature()))
                group->SetTargetIcon(icon, ObjectGuid::Empty, me->GetGUID());
        if (group->GetTargetIcon(EncounterSkull) != boss->GetGUID())
        {
            group->SetTargetIcon(EncounterSkull, boss->GetGUID(), me->GetGUID());
            BotEvent("Combat", "encounter", "priority_mark").Bot(me).UInt("encounter", policy->DungeonEncounterId)
                .UInt("icon", EncounterSkull).UInt("entry", boss->GetEntry()).Str("target", boss->GetName())
                .Str("target_guid", boss->GetGUID().ToString()).UInt("rank", 0).Real("home_yd", boss->GetExactDist(home))
                .UInt("adds", heldForShield).Str("why", "the boss takes damage until its shield lands").Emit();
        }
        return;
    }
    std::sort(adds.begin(), adds.end(), [](Candidate const& a, Candidate const& b)
    {
        // Adds of one rank standing as far from the home (the two Echoes of Jawae): the first summoned first.
        if (a.Rank != b.Rank)
            return a.Rank < b.Rank;
        if (std::abs(a.HomeYd - b.HomeYd) < 2.0f)
            return a.Add->GetGUID().GetCounter() < b.Add->GetGUID().GetCounter();
        return a.HomeYd < b.HomeYd;
    });

    auto findAdd = [&](ObjectGuid guid) -> Candidate const*
    {
        for (Candidate const& candidate : adds)
            if (candidate.Add->GetGUID() == guid)
                return &candidate;
        return nullptr;
    };

    auto place = [&](uint8 icon, Candidate const& candidate, char const* why)
    {
        group->SetTargetIcon(icon, candidate.Add->GetGUID(), me->GetGUID());
        BotEvent("Combat", "encounter", "priority_mark").Bot(me).UInt("encounter", policy->DungeonEncounterId)
            .UInt("icon", icon).UInt("entry", candidate.Add->GetEntry()).Str("target", candidate.Add->GetName())
            .Str("target_guid", candidate.Add->GetGUID().ToString()).UInt("rank", uint32(candidate.Rank))
            .Real("home_yd", candidate.HomeYd).UInt("adds", uint32(adds.size())).Str("why", why).Emit();
    };

    ObjectGuid const skullHolder = group->GetTargetIcon(EncounterSkull);
    ObjectGuid const crossHolder = group->GetTargetIcon(EncounterCross);

    if (adds.empty())
    {
        // Cross is the encounter's second mark only: a dead holder gives it up. Skull goes back to the tank's own
        // target through `TankPlaceSkull`.
        if (!crossHolder.IsEmpty())
        {
            Unit* const holder = ObjectAccessor::GetUnit(*me, crossHolder);
            if (!holder || !holder->IsAlive() || (holder->IsCreature() && broken(holder->ToCreature())))
                group->SetTargetIcon(EncounterCross, ObjectGuid::Empty, me->GetGUID());
        }
        if (!skullHolder.IsEmpty())
            if (Unit* const holder = ObjectAccessor::GetUnit(*me, skullHolder); holder && holder->IsCreature() && broken(holder->ToCreature()))
                group->SetTargetIcon(EncounterSkull, ObjectGuid::Empty, me->GetGUID());
        return;
    }

    // Skull: the first add, unless the holder is an add of the same rank (a kill already under way is not split).
    Candidate const* skull = findAdd(skullHolder);
    if (!skull || skull->Rank > adds.front().Rank)
    {
        place(EncounterSkull, adds.front(), skull ? "a higher-ranked add" : "no priority add holds Skull");
        skull = &adds.front();
    }

    // Cross: the next add after the Skull one.
    Candidate const* next = nullptr;
    // An add of the first rank is the whole raid's kill: Cross never marks a second one of that rank.
    for (Candidate const& candidate : adds)
        if (candidate.Add != skull->Add && (skull->Rank != 0 || candidate.Rank != 0))
        {
            next = &candidate;
            break;
        }
    Candidate const* cross = findAdd(group->GetTargetIcon(EncounterCross));
    if (next && (!cross || cross->Add == skull->Add || cross->Rank > next->Rank))
        place(EncounterCross, *next, "the next priority add");
}

Unit* BotAI::EncounterShieldedTankPick(uint8* iconOut)
{
    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || !policy->BossShieldAura || !boss->HasAura(policy->BossShieldAura))
        return nullptr;

    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;

    // One tank a marked add: an add another party tank already holds leaves this tank the next marked one (each Echo of
    // Jawae has its own tank), and is this tank's only when no other marked add is left.
    Unit* held = nullptr;
    uint8 heldIcon = 0;
    for (uint8 icon : { EncounterSkull, EncounterCross })
    {
        Unit* const unit = ObjectAccessor::GetUnit(*me, group->GetTargetIcon(icon));
        if (unit && BotEncounter::IsPriorityAddInCombat(unit) && IsAssistTargetInReach(unit))
        {
            Unit* const victim = ThreatVictimOf(unit);
            Player* const holder = victim ? victim->ToPlayer() : nullptr;
            if (holder && holder != me && holder->GetGroup() == group && sBotLfgMgr->IsPartyTank(holder))
            {
                if (!held)
                {
                    held = unit;
                    heldIcon = icon;
                }
                continue;
            }
            if (iconOut)
                *iconOut = icon;
            return unit;
        }
    }
    // The marked adds are all held: an unmarked priority add of the fight no tank holds (a second add of the first rank,
    // which no mark names) is this tank's, the nearest first.
    if (held)
    {
        Unit* loose = nullptr;
        for (Unit* const unit : PartyFightEnemies(me))
        {
            if (unit == held || !BotEncounter::IsPriorityAddInCombat(unit) || !IsAssistTargetInReach(unit))
                continue;
            Unit* const victim = ThreatVictimOf(unit);
            Player* const holder = victim ? victim->ToPlayer() : nullptr;
            if (holder && holder != me && holder->GetGroup() == group && sBotLfgMgr->IsPartyTank(holder))
                continue;
            if (!loose || me->GetDistance(unit) < me->GetDistance(loose))
                loose = unit;
        }
        if (loose)
        {
            if (iconOut)
                *iconOut = EncounterUnmarkedAdd;
            return loose;
        }
    }
    if (held && iconOut)
        *iconOut = heldIcon;
    return held;
}

namespace
{
    /// The boss's health when a dealer of its fight first asked for the spread split, and when: the raid's damage rate
    /// on the boss since then sizes how many dealers each walking add needs.
    struct SpreadBossSample
    {
        uint32 FirstMs = 0;
        uint64 FirstHealth = 0;
    };
    std::mutex g_spreadBossLock;
    std::unordered_map<ObjectGuid, SpreadBossSample> g_spreadBoss;

    /// The time a walking add was first estimated to reach the boss's home: the order its dealers take the adds in. Two
    /// adds walking at one speed keep their arrival times, so the order holds while they walk; a mirrored pair at the same
    /// distance would swap places at every tick if the order were the distance measured now.
    std::mutex g_spreadArrivalLock;
    std::unordered_map<ObjectGuid, uint32> g_spreadArrival;
}

bool BotAI::EncounterUnitOffBossFloor(Unit* target)
{
    // A unit within this height of the boss stands on the boss's floor (a step or a slope the boss's spot reaches).
    constexpr float BossFloorStepYd = 4.0f;
    // The navmesh path from the boss's spot that ends farther than this from the unit does not reach it.
    constexpr float BossFloorPathEndYd = 5.0f;
    // A path longer than this many times the straight distance (plus the slack) is a detour round a ledge, not a way up.
    constexpr float BossFloorDetourFactor = 2.0f;
    constexpr float BossFloorDetourSlackYd = 15.0f;
    constexpr uint32 BossFloorReadMs = 1000;

    Creature* const creature = target ? target->ToCreature() : nullptr;
    if (!creature)
        return false;
    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || !boss || creature == boss || creature->GetMap() != boss->GetMap()
        || std::find(policy->BossEntries.begin(), policy->BossEntries.end(), creature->GetEntry()) != policy->BossEntries.end())
        return false;
    float const dz = creature->GetPositionZ() - boss->GetPositionZ();
    if (std::fabs(dz) <= BossFloorStepYd)
        return false;

    uint32 const now = getMSTime();
    if (_offBossFloor.size() > 64)
        _offBossFloor.clear();
    OffFloorRead& read = _offBossFloor[creature->GetGUID()];
    if (read.Ms && getMSTimeDiff(read.Ms, now) < BossFloorReadMs)
        return read.Off;

    PathGenerator path(me);
    bool const ok = path.CalculatePath(boss->GetPositionX(), boss->GetPositionY(), boss->GetPositionZ(),
        creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), false);
    G3D::Vector3 const end = path.GetPath().empty() ? path.GetActualEndPosition() : path.GetPath().back();
    float const endGap = creature->GetExactDist(end.x, end.y, end.z);
    uint32 const type = uint32(path.GetPathType());
    float const straight = boss->GetExactDist(creature);
    float const length = path.GetPathLength();
    bool const off = !ok || ((type & (PATHFIND_INCOMPLETE | PATHFIND_NOPATH)) && endGap > BossFloorPathEndYd)
        || length > straight * BossFloorDetourFactor + BossFloorDetourSlackYd;
    if (off != read.Off || !read.Ms)
        BotEvent("Combat", "target", "off_boss_floor").Bot(me).Str("unit", creature->GetName()).UInt("entry", creature->GetEntry())
            .Str("unit_guid", creature->GetGUID().ToString()).Bool("off", off).Real("dz", dz).Real("boss_yd", straight)
            .UInt("path_type", type).Real("path_yd", length).Real("end_gap", endGap)
            .Real("unit_x", creature->GetPositionX()).Real("unit_y", creature->GetPositionY()).Real("unit_z", creature->GetPositionZ()).Emit();
    read.Ms = now ? now : 1;
    read.Off = off;
    return off;
}

Unit* BotAI::EncounterSpreadPick()
{
    // The time an add is given to die before it reaches the boss's home: the dealers turn, walk and cast first.
    constexpr float SpreadReactionSeconds = 3.0f;
    // The least time an add is sized for (one already at the home still gets a bounded share, not the whole raid).
    constexpr float SpreadMinSeconds = 4.0f;
    // A dealer's share of the boss's damage rate counts this much against an add (the add's own armour and
    // absorb, the dealers' travel and target swaps).
    constexpr float SpreadRateMargin = 1.3f;
    // An add's share before the raid's rate on the boss is known (the first seconds of the fight): a dealer
    // takes 0.02% of the boss's maximum health a second.
    constexpr float SpreadDefaultDealerPctPerSec = 0.02f;
    constexpr uint32 SpreadMinSampleMs = 8000;
    constexpr uint32 SpreadMaxDealersPerAdd = 5;

    _spreadRelease = false;
    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || policy->SpreadAdds.empty())
        return nullptr;
    // While the boss is shielded the dealers not needed on a walking add take the shield's adds, not the boss: a ranged
    // dealer the one the Skull marks (`shieldAdd`), a melee dealer the marked one.
    bool const shielded = policy->BossShieldAura && boss->HasAura(policy->BossShieldAura);
    Unit* const rest = shielded ? nullptr : boss;

    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;

    Position const home = boss->GetHomePosition();
    std::vector<std::pair<float, Creature*>> adds;
    for (uint32 entry : policy->SpreadAdds)
    {
        std::list<Creature*> found;
        BotPerf::Timed(BotPerf::Id::EncounterEntryScan, [&] { me->GetCreatureListWithEntryInGrid(found, entry, EncounterSearchYards); });
        for (Creature* add : found)
            if (add->IsAlive() && add->IsInCombat() && me->IsValidAttackTarget(add)
                && !add->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB).empty() && BotEncounter::OnArenaFloor(add))
                adds.emplace_back(add->GetExactDist2d(home), add);
    }
    // A caster reaches an add from the spot it stands on: the add is within its cast reach (the reach its ranged stand
    // measures a slot by). A caster no add reaches stays on the boss: its ranged stand holds its spot on the ring, and a
    // share it cannot cast at is given back by the stand (`UpdateEncounterRoleStand`) or walked to. An add it already took
    // is kept SpreadHoldSlackYd past that reach, so an add walking along the edge of it does not turn the dealer back
    // and forth.
    constexpr float SpreadHoldSlackYd = 1.5f;
    auto const inCastReach = [&](Player* dealer, Creature* add, float slack = 0.0f)
    {
        return dealer->GetExactDist(add) - add->GetCombatReach() <= PostureReach(dealer, CombatPosture::Ranged) - 1.0f + slack;
    };
    // While the boss is shielded a ranged dealer no walking add takes fights the shield's add the Skull marks (the Echo of
    // Jawae whose Soul Transfer runs first): the shield's adds die one at a time, and the dealer's stand walks it along the
    // ring to a spot that reaches the marked one. With no shield's add under Skull it fights the one it reaches from its
    // spot, else the one nearest it.
    auto const isShieldAdd = [&](Unit const* unit)
    {
        return unit && unit->IsCreature()
            && std::find(policy->PriorityAdds.begin(), policy->PriorityAdds.end(), unit->GetEntry()) != policy->PriorityAdds.end()
            && std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), unit->GetEntry()) == policy->SpreadAdds.end();
    };
    // Once the shield's adds fight, a dealer no walking add takes goes to the one that dies first (the one summoned first,
    // which the Skull takes when the shield lands), before the shield lands: the melee's walk across the room is done by
    // then, and the ranged cast from a stand that reaches both it and the boss (`UpdateEncounterRoleStand`). The first add
    // dies before the second's Soul Transfer and before the Intermission's Restless Amani rise.
    auto const firstShieldAdd = [&]() -> Unit*
    {
        Creature* first = nullptr;
        for (uint32 entry : policy->PriorityAdds)
        {
            if (std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), entry) != policy->SpreadAdds.end())
                continue;
            std::list<Creature*> found;
            BotPerf::Timed(BotPerf::Id::EncounterEntryScan, [&] { me->GetCreatureListWithEntryInGrid(found, entry, EncounterSearchYards); });
            for (Creature* add : found)
                if (BotEncounter::IsPriorityAddInCombat(add) && (!first || add->GetGUID().GetCounter() < first->GetGUID().GetCounter()))
                    first = add;
            if (first)
                break;
        }
        return first && IsAssistTargetInReach(first) && !CarriesNoDamageMark(first) ? first : nullptr;
    };
    auto const shieldAdd = [&]() -> Unit*
    {
        if (!shielded && policy->BossShieldAura)
            return firstShieldAdd();
        if (!shielded || ResolveCombatPosture(me) == CombatPosture::Melee)
            return nullptr;
        if (Unit* const skull = ObjectAccessor::GetUnit(*me, group->GetTargetIcon(EncounterSkull)); isShieldAdd(skull)
            && BotEncounter::IsPriorityAddInCombat(skull) && IsAssistTargetInReach(skull) && !CarriesNoDamageMark(skull))
            return skull;
        Creature* best = nullptr;
        bool bestReach = false;
        float bestYd = 0.0f;
        for (uint32 entry : policy->PriorityAdds)
        {
            if (std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), entry) != policy->SpreadAdds.end())
                continue;
            std::list<Creature*> found;
            BotPerf::Timed(BotPerf::Id::EncounterEntryScan, [&] { me->GetCreatureListWithEntryInGrid(found, entry, EncounterSearchYards); });
            for (Creature* add : found)
            {
                if (!BotEncounter::IsPriorityAddInCombat(add) || !IsAssistTargetInReach(add) || CarriesNoDamageMark(add))
                    continue;
                bool const reach = inCastReach(me, add);
                float const yd = me->GetExactDist(add);
                if (!best || (reach && !bestReach) || (reach == bestReach && yd < bestYd))
                {
                    best = add;
                    bestReach = reach;
                    bestYd = yd;
                }
            }
        }
        return best;
    };
    if (adds.empty())
        return shieldAdd();
    // The adds in order of their arrival at the home, as first estimated (the nearest first when they rise together).
    std::vector<uint32> arrival(adds.size());
    {
        uint32 const at = getMSTime();
        std::lock_guard<std::mutex> guard(g_spreadArrivalLock);
        if (g_spreadArrival.size() > 512)
            g_spreadArrival.clear();
        for (std::size_t i = 0; i < adds.size(); ++i)
        {
            Creature* const add = adds[i].second;
            float const speed = add->GetSpeed(add->IsWalking() ? MOVE_WALK : MOVE_RUN);
            uint32 const eta = !add->movespline->Finalized() && speed > 0.0f ? uint32(adds[i].first / speed * 1000.0f) : 0;
            arrival[i] = g_spreadArrival.try_emplace(add->GetGUID(), at + eta).first->second;
        }
    }
    std::vector<std::size_t> order(adds.size());
    for (std::size_t i = 0; i < order.size(); ++i)
        order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b)
    {
        return arrival[a] != arrival[b] ? arrival[a] < arrival[b] : adds[a].second->GetGUID() < adds[b].second->GetGUID();
    });
    {
        std::vector<std::pair<float, Creature*>> sorted;
        sorted.reserve(adds.size());
        for (std::size_t i : order)
            sorted.push_back(adds[i]);
        adds.swap(sorted);
    }

    // A walking add's barrier (Gravebound Advance) absorbs magic damage only. The spell casters break it; the melee and
    // the hunters (their pets with them) take its health down beside them, so it dies the moment the barrier breaks. Every
    // dealer computes the same split from the same positions: each add, the first expected at the home first, takes the
    // casters nearest it, and the melee and hunters nearest it within their short reach.
    auto const isCaster = [](Player* member)
    {
        return member->GetClass() != CLASS_HUNTER && ResolveCombatPosture(member) == CombatPosture::Ranged;
    };
    std::vector<Player*> dealers;
    std::vector<Player*> physical;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && member->IsAlive() && member->GetMap() == me->GetMap() && !sBotLfgMgr->IsPartyTank(member)
            && !sBotRotationMgr->IsPartyHealer(member))
            (isCaster(member) ? dealers : physical).push_back(member);
    }
    std::sort(dealers.begin(), dealers.end(), [](Player* a, Player* b) { return a->GetGUID() < b->GetGUID(); });
    std::sort(physical.begin(), physical.end(), [](Player* a, Player* b) { return a->GetGUID() < b->GetGUID(); });
    auto const self = std::find(dealers.begin(), dealers.end(), me);
    auto const physicalSelf = std::find(physical.begin(), physical.end(), me);
    bool const meCaster = self != dealers.end();
    if (!meCaster && physicalSelf == physical.end())
        return rest && IsAssistTargetInReach(rest) ? rest : nullptr;

    // An add within a dealer's reach plus this short walk is one the dealer reaches before the add has walked far; an
    // add further away is left to the dealers nearer it. A melee dealer meets an add coming at it on its own side of the
    // home, out where the casters break the barrier, and does not cross the room.
    constexpr float SpreadWalkYd = 12.0f;
    constexpr float SpreadMeleeWalkYd = 30.0f;
    auto const takeYdOf = [&](Player* dealer)
    {
        CombatPosture const posture = ResolveCombatPosture(dealer);
        return PostureReach(dealer, posture) + (posture == CombatPosture::Melee ? SpreadMeleeWalkYd : SpreadWalkYd);
    };
    float const takeYd = takeYdOf(me);
    // A dealer reaches an add: a caster or a hunter from its spot (above), a melee dealer within its short walk.
    auto const inReach = [&](Player* dealer, Creature* add, float slack = 0.0f)
    {
        if (ResolveCombatPosture(dealer) != CombatPosture::Melee)
            return inCastReach(dealer, add, slack);
        return dealer->GetExactDist(add) <= takeYdOf(dealer);
    };
    // Physical damage stops at the add's last point of health while the barrier holds: below this share of its
    // health a melee or hunter dealer leaves it to the casters.
    constexpr float SpreadPhysicalFloorPct = 5.0f;

    // A dealer keeps the walking add it took for SpreadHoldMs while the add still carries its barrier and stands within
    // the dealer's reach plus the short walk, or the dealer's stand walk to it is under way: the split below moves with
    // every step of the adds and every change of the raid's rate, and a dealer that follows each change turns and walks
    // between adds instead of casting at one.
    constexpr uint32 SpreadHoldMs = 5000;
    uint32 const holdNow = getMSTime();
    if (!_spreadHeld.IsEmpty() && holdNow < _spreadHeldUntilMs)
        for (auto const& [distance, add] : adds)
            if (add->GetGUID() == _spreadHeld && IsAssistTargetInReach(add)
                && (meCaster || add->GetHealthPct() > SpreadPhysicalFloorPct)
                && (inReach(me, add, SpreadHoldSlackYd) || (ResolveCombatPosture(me) == CombatPosture::Melee && me->GetVictim() == add && IsStandWalking())))
                return add;
    auto const held = [&](Unit* add, char const* how) -> Unit*
    {
        if (add && add->GetGUID() != _spreadHeld)
        {
            _spreadHeld = add->GetGUID();
            _spreadHeldUntilMs = holdNow + SpreadHoldMs;
            BotEvent("Combat", "target", "spread").Bot(me).Str("how", how).Str("target", add->GetName())
                .Str("target_guid", add->GetGUID().ToString()).Real("victim_yd", me->GetExactDist(add))
                .Real("take_yd", takeYd).UInt("dealers", uint32(dealers.size() + physical.size())).UInt("adds", uint32(adds.size()))
                .Real("add_hp_pct", add->GetHealthPct()).Emit();
        }
        return add;
    };

    // A dealer's damage a second: the raid's rate on the boss since the first ask, over all its damage dealers (the
    // melee and hunters' damage is in that rate).
    uint32 const now = getMSTime();
    float dealerRate = boss->GetMaxHealth() * SpreadDefaultDealerPctPerSec / 100.0f;
    {
        std::lock_guard<std::mutex> guard(g_spreadBossLock);
        auto [it, inserted] = g_spreadBoss.try_emplace(boss->GetGUID());
        if (inserted || !it->second.FirstMs)
            it->second = { now ? now : 1, boss->GetHealth() };
        uint32 const sampleMs = getMSTimeDiff(it->second.FirstMs, now);
        if (sampleMs >= SpreadMinSampleMs && it->second.FirstHealth > boss->GetHealth())
            dealerRate = std::max(dealerRate * 0.25f,
                float(it->second.FirstHealth - boss->GetHealth()) / (sampleMs / 1000.0f) / (dealers.size() + physical.size()));
    }

    // The time an add has left before it reaches the home at its own speed.
    auto const secondsLeft = [&](float distance, Creature* add)
    {
        float const speed = add->GetSpeed(add->IsWalking() ? MOVE_WALK : MOVE_RUN);
        return !add->movespline->Finalized() && speed > 0.0f
            ? std::max(SpreadMinSeconds, distance / speed - SpreadReactionSeconds) : 30.0f;
    };

    // A melee or hunter dealer: each add in turn, the first expected at the home first, takes the ones it needs to take
    // its health down before it gets home, nearest the add first and only those that reach it (`inReach`).
    // A dealer no add takes fights the boss, and leaves an add whose barrier still holds.
    if (!meCaster)
    {
        constexpr uint32 SpreadMaxPhysicalPerAdd = 3;
        std::size_t const physicalRank = std::size_t(physicalSelf - physical.begin());
        std::vector<bool> taken(physical.size(), false);
        for (auto const& [distance, add] : adds)
        {
            if (add->GetHealthPct() <= SpreadPhysicalFloorPct)
                continue;
            uint32 const need = std::clamp<uint32>(uint32(std::ceil(float(add->GetHealth()) * SpreadRateMargin
                / (dealerRate * secondsLeft(distance, add)))), 1, SpreadMaxPhysicalPerAdd);
            // An add on a ledge no walkable way joins to the boss's floor is the casters' and the hunters' until it comes
            // down: no melee dealer is counted for it.
            bool const offFloor = EncounterUnitOffBossFloor(add);
            std::vector<std::pair<float, std::size_t>> nearest;
            for (std::size_t d = 0; d < physical.size(); ++d)
                if (float const yd = physical[d]->GetExactDist(add); !taken[d] && inReach(physical[d], add)
                    && !(offFloor && ResolveCombatPosture(physical[d]) == CombatPosture::Melee))
                    nearest.emplace_back(yd, d);
            std::sort(nearest.begin(), nearest.end());
            for (std::size_t k = 0; k < nearest.size() && k < need; ++k)
            {
                taken[nearest[k].second] = true;
                if (nearest[k].second == physicalRank && IsAssistTargetInReach(add))
                    return held(add, "physical_share");
            }
        }
        Unit* const victim = me->GetVictim();
        _spreadRelease = victim && std::any_of(adds.begin(), adds.end(), [victim](auto const& entry) { return entry.second == victim; });
        if (Unit* const add = shieldAdd())
            return add;
        return rest && IsAssistTargetInReach(rest) ? rest : nullptr;
    }
    std::size_t const rank = std::size_t(self - dealers.begin());

    // A dealer that cannot reach its add takes the first add it reaches instead, else the boss.
    auto const reachable = [&](std::size_t from) -> Unit*
    {
        for (std::size_t i = 0; i < adds.size(); ++i)
            if (Creature* const add = adds[(from + i) % adds.size()].second; IsAssistTargetInReach(add) && inCastReach(me, add))
                return held(add, "share");
        if (Unit* const add = shieldAdd())
            return add;
        return rest && IsAssistTargetInReach(rest) ? rest : nullptr;
    };

    // Each add in turn, the first expected at the home first, takes the casters it needs to break its barrier before it
    // gets there (the absorb left over the time it has left at its own speed): the dealers not yet given an add, nearest
    // the add first, and only the casters that reach it from their spots.
    std::vector<bool> taken(dealers.size(), false);
    std::size_t next = 0;
    for (std::size_t i = 0; i < adds.size(); ++i)
    {
        if (next >= dealers.size())
            break;
        auto const& [distance, add] = adds[i];
        float effective = 0.0f;
        for (AuraEffect const* absorb : add->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
            effective += float(std::max<int64>(0, int64(absorb->GetAmount())));
        uint32 const need = std::clamp<uint32>(uint32(std::ceil(effective * SpreadRateMargin / (dealerRate * secondsLeft(distance, add)))),
            1, SpreadMaxDealersPerAdd);
        // An add on a ledge no walkable way joins to the boss's floor takes only the casters that already reach it: a
        // caster walking to one climbs the slope after it.
        bool const offFloor = EncounterUnitOffBossFloor(add);
        std::vector<std::pair<float, std::size_t>> nearest;
        for (std::size_t d = 0; d < dealers.size(); ++d)
            if (float const yd = dealers[d]->GetExactDist(add); !taken[d] && inCastReach(dealers[d], add)
                && !(offFloor && yd - add->GetCombatReach() > PostureReach(dealers[d], CombatPosture::Ranged)))
                nearest.emplace_back(yd, d);
        std::sort(nearest.begin(), nearest.end());
        for (std::size_t k = 0; k < nearest.size() && k < need; ++k)
        {
            taken[nearest[k].second] = true;
            ++next;
            if (nearest[k].second == rank)
                return reachable(i);
        }
    }

    // The casters left over join an add too: an add whose own dealers are dead, out of reach or busy with a mechanic
    // still has its barrier broken before it gets home. A leftover caster takes the nearest add it reaches from its spot,
    // else an add it reaches that gets home within SpreadUrgentSeconds with its barrier still up, else the boss: a
    // caster far from every add casts at the boss rather than walk across the room. While the boss is shielded the
    // shield's adds are the kill that ends it: the casters left over stay on them, and join only an urgent add.
    std::size_t leftRank = 0;
    for (std::size_t d = 0; d < rank; ++d)
        leftRank += taken[d] ? 0 : 1;
    constexpr float SpreadUrgentSeconds = 10.0f;
    std::vector<std::size_t> urgent;
    for (std::size_t i = 0; i < adds.size(); ++i)
    {
        Creature* const add = adds[i].second;
        float const speed = add->GetSpeed(add->IsWalking() ? MOVE_WALK : MOVE_RUN);
        if (!add->movespline->Finalized() && speed > 0.0f && adds[i].first / speed <= SpreadUrgentSeconds && inCastReach(me, add))
            urgent.push_back(i);
    }
    if (!shielded)
    {
        Creature* close = nullptr;
        float closeYd = std::numeric_limits<float>::max();
        for (auto const& [distance, add] : adds)
            if (float const yd = me->GetExactDist(add); yd < closeYd && inCastReach(me, add) && IsAssistTargetInReach(add)
                && !(EncounterUnitOffBossFloor(add) && yd - add->GetCombatReach() > PostureReach(me, CombatPosture::Ranged)))
            {
                close = add;
                closeYd = yd;
            }
        if (close)
            return held(close, "leftover_near");
    }
    if (!urgent.empty())
        if (Creature* const add = adds[urgent[leftRank % urgent.size()]].second; IsAssistTargetInReach(add))
            return held(add, "leftover_urgent");

    // No add in reach: the boss (while it is shielded, the shield's add nearest).
    if (Unit* const add = shieldAdd())
        return add;
    return rest && IsAssistTargetInReach(rest) ? rest : nullptr;
}

bool BotAI::UpdateEncounterTankSwap()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterTankSwap);
    if (!me->IsAlive() || !me->IsInCombat() || !sBotLfgMgr->IsPartyTank(me))
        return false;

    uint32 const now = getMSTime();
    if (_encounterSwapMs && getMSTimeDiff(_encounterSwapMs, now) < 1500)
        return false;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    // The controller's tank lane runs this encounter's tanks: the tank carries out its taunt order.
    if (policy && policy->TankEachBoss)
        return RunTankTaunt(*policy);
    if (!policy || !policy->TankSwap.Aura || !policy->TankSwap.Stacks)
        return false;

    uint32 const ownStacks = me->GetAuraCount(policy->TankSwap.Aura);
    // A tank that carries the policy's carried aura walks it to its drop: it takes no boss, and the other tank takes the
    // boss off it at once (below) while its own stacks are below the swap's, so the boss stays at the stand.
    if (policy->Carried.Aura && me->HasAura(policy->Carried.Aura))
        return false;

    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(me, BotRotationDsl::DerivedSpell::Taunt);
    SpellInfo const* const tauntInfo = taunt ? sSpellMgr->GetSpellInfo(taunt, me->GetMap()->GetDifficultyID()) : nullptr;
    auto tauntOff = [&](Creature* boss, Player* holder, uint32 holderStacks, char const* why)
    {
        _encounterSwapMs = now ? now : 1;
        if (me->IsNonMeleeSpellCast(false))
            me->InterruptNonMeleeSpells(false);
        FaceForAction(me, boss);
        SpellCastResult const result = me->CastSpell(boss, taunt, CastSpellExtraArgs());
        BotEvent("Combat", "encounter", "tank_swap").Bot(me).UInt("encounter", policy->DungeonEncounterId)
            .Str("boss", boss->GetName()).Str("from", holder->GetName()).Str("why", why).UInt("aura", policy->TankSwap.Aura)
            .UInt("from_stacks", holderStacks).UInt("own_stacks", ownStacks).UInt("taunt", taunt)
            .Str("result", result == SPELL_CAST_OK ? "taunted" : "failed").UInt("cast_result", uint32(result)).Emit();
        if (result != SPELL_CAST_OK)
            return false;
        if (_assistTarget != boss->GetGUID())
        {
            _assistTarget = boss->GetGUID();
            _assistTargetSinceMs = now;
        }
        return true;
    };

    // A walk-out cast at the other tank, which holds the boss: this tank comes back into taunt range of the boss for the
    // cast (off an add it held), so its taunt is there when the cast lands.
    for (Creature* boss : BotEncounter::EngagedBosses(me, *policy))
    {
        Spell const* const spell = boss->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        Unit* const castTarget = spell ? spell->m_targets.GetUnitTarget() : nullptr;
        if (!castTarget || castTarget == me || ThreatVictimOf(boss) != castTarget || !castTarget->IsPlayer()
            || !sBotLfgMgr->IsPartyTank(castTarget->ToPlayer()))
            continue;
        bool walkOutCast = false;
        for (BotEncounter::WalkOutRule const& rule : policy->WalkOuts)
            walkOutCast = walkOutCast || (rule.CasterEntry == boss->GetEntry() && rule.CastSpell == spell->GetSpellInfo()->Id);
        if (!walkOutCast || (me->IsWithinDistInMap(boss, TauntReturnYards) && me->IsWithinLOSInMap(boss)))
            continue;
        float const angle = boss->GetAbsoluteAngle(me);
        float const x = boss->GetPositionX() + std::cos(angle) * (TauntReturnYards - 5.0f);
        float const y = boss->GetPositionY() + std::sin(angle) * (TauntReturnYards - 5.0f);
        if (!_encounterTauntReturn)
            BotEvent("Combat", "encounter", "taunt_return").Bot(me).UInt("encounter", policy->DungeonEncounterId)
                .Str("boss", boss->GetName()).UInt("spell", spell->GetSpellInfo()->Id).Str("target", castTarget->GetName())
                .Real("boss_yd", me->GetExactDist2d(boss)).Real("cast_left_ms", float(std::max(spell->GetTimer(), 0))).Emit();
        _encounterTauntReturn = true;
        _tankSwapWalked = true;
        EncounterMoveTo(x, y, boss->GetPositionZ(), "taunt_return");
        return true;
    }
    _encounterTauntReturn = false;

    // A walk-out cast landed on the tank that holds the boss (the target walked out for the cast): this tank taunts the
    // boss at once, whatever the stacks, so the boss stays at its stand instead of following the target. The taunt
    // waits for the cast to land: a taunt during the cast breaks it.
    if (Player* holder = nullptr; Creature* const boss = WalkOutLandedOnTank(*policy, &holder))
        if (holder != me && tauntInfo && me->GetSpellHistory()->IsReady(tauntInfo) && me->IsWithinDistInMap(boss, TauntRangeYards)
            && me->IsWithinLOSInMap(boss))
            return tauntOff(boss, holder, holder->GetAuraCount(policy->TankSwap.Aura), "walk_out");

    // At half the swap's stacks or more this tank takes the boss only off a tank that carries the carried aura, which it
    // does whatever its own stacks: the boss must not follow the carrier out.
    bool const carrierSwapOnly = ownStacks * 2 >= policy->TankSwap.Stacks;

    // A swap waits for a hold cast to resolve: the cast of a boss, then its aura on a member.
    for (uint32 holdCast : policy->TankSwap.HoldCasts)
    {
        for (Creature* candidate : BotEncounter::EngagedBosses(me, *policy))
            for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
                if (Spell const* const spell = candidate->GetCurrentSpell(slot); spell && spell->GetSpellInfo()->Id == holdCast)
                    return false;
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member->IsInMap(me) && member->HasAura(holdCast))
                    return false;
    }

    std::vector<Creature*> const engaged = BotEncounter::EngagedBosses(me, *policy);
    auto const stacksFor = [&](Player const* tank, Creature const* /*boss*/) -> uint32
    {
        return tank->GetAuraCount(policy->TankSwap.Aura);
    };

    // The boss whose tank carries the stacks (an encounter of several bosses: any of them).
    Creature* boss = nullptr;
    Player* holder = nullptr;
    uint32 holderStacks = 0;
    for (Creature* candidate : engaged)
    {
        Unit* const victim = ThreatVictimOf(candidate);
        Player* const tank = victim ? victim->ToPlayer() : nullptr;
        if (!tank || tank == me || !IsPartyMate(tank) || !sBotLfgMgr->IsPartyTank(tank))
            continue;
        uint32 const stacks = stacksFor(tank, candidate);
        bool const carrying = policy->Carried.Aura && tank->HasAura(policy->Carried.Aura);
        if (((stacks >= policy->TankSwap.Stacks && !carrierSwapOnly) || carrying) && stacks >= holderStacks)
        {
            boss = candidate;
            holder = tank;
            holderStacks = stacks;
        }
    }
    if (!boss)
        return false;

    // A taunt on charges (Torment) is ready only with a charge left: HasCooldown does not see a spent charge.
    if (!tauntInfo || !me->GetSpellHistory()->IsReady(tauntInfo) || !me->IsWithinDistInMap(boss, 30.0f) || !me->IsWithinLOSInMap(boss))
        return false;
    return tauntOff(boss, holder, holderStacks, "stacks");
}

Creature* BotAI::WalkOutLandedOnTank(BotEncounter::Policy const& policy, Player** holderOut) const
{
    for (Creature* boss : BotEncounter::EngagedBosses(me, policy))
    {
        Unit* const victim = ThreatVictimOf(boss);
        Player* const holder = victim ? victim->ToPlayer() : nullptr;
        if (!holder || !holder->IsAlive() || !holder->IsInMap(me) || !sBotLfgMgr->IsPartyTank(holder))
            continue;
        for (BotEncounter::WalkOutRule const& rule : policy.WalkOuts)
            if (rule.CasterEntry == boss->GetEntry() && holder->HasAura(rule.CastSpell, boss->GetGUID()))
            {
                if (holderOut)
                    *holderOut = holder;
                return boss;
            }
    }
    return nullptr;
}

bool BotAI::OtherTankCanTaunt(Creature* boss, uint32 withinMs) const
{
    Group* const group = me->GetGroup();
    if (!group)
        return false;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == me || !member->IsAlive() || !member->IsInMap(me) || !sBotLfgMgr->IsPartyTank(member))
            continue;
        // A tank in taunt range, or one that walks into it before the cast lands (UpdateEncounterTankSwap brings it back
        // from an add); its walk counts at 70% of its run speed for the detours.
        bool const inRange = member->IsWithinDistInMap(boss, TauntRangeYards) && member->IsWithinLOSInMap(boss);
        float const reachYd = member->GetSpeed(MOVE_RUN) * 0.7f * float(withinMs) / 1000.0f;
        if (!inRange && member->GetExactDist2d(boss) > TauntRangeYards + reachYd)
            continue;
        // A tank that carries the encounter's carried aura walks it to its drop and takes no boss (UpdateEncounterTankSwap).
        if (BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(member); policy && policy->Carried.Aura
            && member->HasAura(policy->Carried.Aura))
            continue;
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(member, BotRotationDsl::DerivedSpell::Taunt);
        SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, member->GetMap()->GetDifficultyID()) : nullptr;
        if (info && (member->GetSpellHistory()->IsReady(info) || member->GetSpellHistory()->GetRemainingCooldown(info) <= Milliseconds(withinMs)))
            return true;
    }
    return false;
}

bool BotAI::UpdateEncounterIntercept()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterIntercept);
    auto release = [this]()
    {
        _encounterInterceptAdd.Clear();
        _encounterInterceptMoveMs = 0;
        return false;
    };

    Group* const group = me->GetGroup();
    if (!me->IsAlive() || !group || !me->IsInCombat() || sBotLfgMgr->IsPartyTank(me) || sBotRotationMgr->IsPartyHealer(me))
        return release();

    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    if (!policy || policy->InterceptAdds.empty())
        return release();

    constexpr float InterceptSearchYards = 60.0f;
    std::vector<Creature*> adds;
    for (uint32 entry : policy->InterceptAdds)
    {
        std::list<Creature*> found;
        BotPerf::Timed(BotPerf::Id::EncounterCasterScan, [&] { me->GetCreatureListWithEntryInGrid(found, entry, InterceptSearchYards); });
        for (Creature* add : found)
            if (add->IsAlive())
                adds.push_back(add);
    }
    if (adds.empty())
        return release();
    std::sort(adds.begin(), adds.end(), [](Creature const* a, Creature const* b) { return a->GetGUID() < b->GetGUID(); });

    std::vector<Player*> members;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && member->IsAlive() && member->GetMap() == me->GetMap() && !sBotLfgMgr->IsPartyTank(member)
            && !sBotRotationMgr->IsPartyHealer(member))
            members.push_back(member);
    }

    // Every member computes the same assignment: each add, in guid order, takes the nearest member not yet taken.
    Creature* mine = nullptr;
    std::vector<Player*> taken;
    for (Creature* add : adds)
    {
        Player* best = nullptr;
        float bestDistance = 0.0f;
        for (Player* member : members)
        {
            if (std::find(taken.begin(), taken.end(), member) != taken.end())
                continue;
            float const distance = member->GetExactDist2d(add);
            if (!best || distance < bestDistance || (distance == bestDistance && member->GetGUID() < best->GetGUID()))
            {
                best = member;
                bestDistance = distance;
            }
        }
        if (!best)
            break;
        taken.push_back(best);
        if (best == me)
        {
            mine = add;
            break;
        }
    }
    if (!mine)
        return release();

    uint32 const now = getMSTime();
    if (_encounterInterceptAdd != mine->GetGUID())
    {
        _encounterInterceptAdd = mine->GetGUID();
        _encounterInterceptMoveMs = 0;
        BotEvent("Combat", "encounter", "intercept").Bot(me).UInt("encounter", policy->DungeonEncounterId)
            .UInt("entry", mine->GetEntry()).Str("add", mine->GetName()).Real("distance", me->GetExactDist2d(mine)).Emit();
    }
    if (!_encounterInterceptMoveMs || getMSTimeDiff(_encounterInterceptMoveMs, now) >= 300)
    {
        _encounterInterceptMoveMs = now ? now : 1;
        me->GetMotionMaster()->MovePoint(0, mine->GetPositionX(), mine->GetPositionY(), mine->GetPositionZ());
    }
    return true;
}

bool BotAI::UpdateEncounterArena()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterArena);
    BotEncounter::Policy const* const policy = me->IsAlive() && me->IsInCombat() && me->GetGroup() ? BotEncounter::ActiveArena(me) : nullptr;
    float const yd = policy ? std::hypot(me->GetPositionX() - policy->Arena.X, me->GetPositionY() - policy->Arena.Y) : 0.0f;
    // A bot fighting an add that stands inside the rim (an Echo of Jawae, 49 yd out on the 50 yd floor) stands where it
    // reaches it: its spot round the add lies up to the add's reach and its own past the add, a few yards past the rim.
    constexpr float ArenaAddReachSlackYd = 2.0f;
    constexpr float ArenaAddReachMaxYd = 6.0f;
    float limit = policy ? policy->Arena.Radius : 0.0f;
    if (Unit* const victim = policy ? me->GetVictim() : nullptr; victim && BotEncounter::IsPriorityAddInCombat(victim)
        && !BotEncounter::IsWalkingSpreadAdd(victim))
    {
        float const victimYd = std::hypot(victim->GetPositionX() - policy->Arena.X, victim->GetPositionY() - policy->Arena.Y);
        if (victimYd <= policy->Arena.Radius)
            limit = std::min(std::max(limit, victimYd + victim->GetCombatReach() + me->GetCombatReach() + ArenaAddReachSlackYd),
                policy->Arena.Radius + ArenaAddReachMaxYd);
    }
    if (!policy || yd <= limit)
    {
        if (_encounterArenaOut)
            BotEvent("Combat", "encounter", "arena_in").Bot(me).Real("centre_yd", yd).Emit();
        _encounterArenaOut = false;
        return false;
    }

    // Back in on the bot's bearing from the centre, a few yards inside the rim.
    constexpr float InsideYd = 4.0f;
    float const angle = std::atan2(me->GetPositionY() - policy->Arena.Y, me->GetPositionX() - policy->Arena.X);
    float const radius = std::max(policy->Arena.Radius - InsideYd, 0.0f);
    float const x = policy->Arena.X + std::cos(angle) * radius;
    float const y = policy->Arena.Y + std::sin(angle) * radius;
    if (!_encounterArenaOut)
        BotEvent("Combat", "encounter", "arena_walk_in").Bot(me).UInt("encounter", policy->DungeonEncounterId)
            .Real("centre_yd", yd).Real("radius", policy->Arena.Radius).Real("spot_x", x).Real("spot_y", y).Emit();
    _encounterArenaOut = true;
    EncounterMoveTo(x, y, me->GetPositionZ(), "arena");
    return true;
}

namespace
{
    // The soakers are the members nearest the circle, every role but the tanks', up to the rule's count, that reach it
    // before the cast lands: a damage dealer within the circle's radius plus the run it makes in the cast time left (less
    // BOT_SOAK_REACTION_MS to turn and start), and never less than BOT_SOAK_MAX_WALK_YD; a healer within
    // BOT_SOAK_MAX_WALK_YD, as it is not walked across the room and back for it. While fewer than BOT_SOAK_MIN_SOAKERS
    // stand that near, the nearest damage dealers beyond it fill the circle up to that many: fewer leave each soaker a
    // share it does not survive.
    constexpr float BOT_SOAK_MAX_WALK_YD = 30.0f;
    constexpr std::size_t BOT_SOAK_MIN_SOAKERS = 8;
    constexpr int32 BOT_SOAK_REACTION_MS = 1500;
    // The executor's own reach check leaves this to turn and start: the planner already chose a member that reaches.
    constexpr int64 BOT_SOAK_ORDER_REACTION_MS = 500;

    void TrimSoakers(std::vector<std::pair<float, Player*>>& candidates, std::size_t soakers, int32 remainingMs, float radius)
    {
        float const runSeconds = float(std::max(remainingMs - BOT_SOAK_REACTION_MS, 0)) / 1000.0f;
        auto const reaches = [&](std::pair<float, Player*> const& candidate)
        {
            if (candidate.first <= BOT_SOAK_MAX_WALK_YD)
                return true;
            if (sBotRotationMgr->IsPartyHealer(candidate.second))
                return false;
            return candidate.first <= radius + candidate.second->GetSpeed(MOVE_RUN) * runSeconds;
        };
        std::vector<std::pair<float, Player*>> kept;
        for (auto const& candidate : candidates)
            if (kept.size() < soakers && reaches(candidate))
                kept.push_back(candidate);
        for (auto const& candidate : candidates)
            if (kept.size() < std::min(soakers, BOT_SOAK_MIN_SOAKERS) && !reaches(candidate)
                && !sBotRotationMgr->IsPartyHealer(candidate.second))
                kept.push_back(candidate);
        candidates = std::move(kept);
    }
}

void BotAI::MoveIntoSoak(WorldObject const* centre, float offsetYd, float keepYd)
{
    if (me->GetExactDist2d(centre) <= keepYd)
    {
        if (me->isMoving())
            me->StopMoving();
        return;
    }
    uint32 const now = getMSTime();
    if (_encounterSoakMoveMs && getMSTimeDiff(_encounterSoakMoveMs, now) < 500)
        return;
    _encounterSoakMoveMs = now ? now : 1;
    float const angle = centre->GetAbsoluteAngle(me);
    float const x = centre->GetPositionX() + offsetYd * std::cos(angle);
    float const y = centre->GetPositionY() + offsetYd * std::sin(angle);
    float z = centre->GetPositionZ();
    me->UpdateAllowedPositionZ(x, y, z);
    float dx = x, dy = y, dz = z;
    BotEncounter::DetourFor(me, dx, dy, dz);
    if (UseWalkAbility(dx, dy, dz, "soak") != 2)
        me->GetMotionMaster()->MovePoint(0, dx, dy, dz);
}

Optional<bool> BotAI::ExecuteSoakOrder()
{
    Group const* const group = me->GetGroup();
    if (!group)
        return {};
    struct Mine
    {
        uint64 Id = 0;
        BotOrder::OrderState State = BotOrder::OrderState::Issued;
        ObjectGuid Caster;
        ObjectGuid Centre;
        uint32 Spell = 0;
        uint32 LandMs = 0;
        float Radius = 0.0f;
        uint8 Rank = 0;
        uint8 Planned = 0;
        bool Marked = false;
    };
    Optional<Mine> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return {};
        BotSoakPlan::Lane lane = controller->SoakLane();
        if (!lane.Planned(group->GetGUID()))
            return {};
        if (BotOrder::Order const* const order = lane.OpenOrderOf(me->GetGUID()))
            mine = Mine{ order->Id, order->State, order->Soak.Caster, order->Target, order->Spell, order->Soak.LandMs,
                order->Soak.Radius, order->Soak.Rank, order->Soak.Planned, order->Soak.Marked };
    }
    if (!mine)
        return false;

    uint32 const now = getMSTime();
    // The centre is the marked member, the casting creature, or the areatrigger of an areatrigger rule.
    WorldObject* const centre = mine->Marked ? me : ObjectAccessor::GetWorldObject(*me, mine->Centre);
    Unit const* const centreUnit = centre ? centre->ToUnit() : nullptr;
    bool const centreGone = !centre || !centre->IsInWorld() || (centreUnit && !centreUnit->IsAlive())
        || (centre->IsAreaTrigger() && centre->ToAreaTrigger()->IsRemoved());
    float const distance = centre ? me->GetExactDist2d(centre) : 0.0f;

    // The executor's check, on every tick until the bot stands in the circle: the reasons it cannot carry the order out
    // before the cast lands. A soaker still outside the circle that can no longer reach it in the time left refuses, so
    // the controller gives the soak to a member that can.
    bool const inside = mine->Marked || (centre && distance <= mine->Radius);
    BotOrder::Reason refusal = BotOrder::Reason::None;
    if (mine->State != BotOrder::OrderState::Fired)
    {
        if (!me->IsAlive())
            refusal = BotOrder::Reason::Dead;
        else if (centreGone || centre->GetMap() != me->GetMap())
            refusal = BotOrder::Reason::TargetGone;
        else if (!inside)
        {
            float const runSeconds = float(std::max<int64>(BotOrder::Diff(mine->LandMs, now) - BOT_SOAK_ORDER_REACTION_MS, 0)) / 1000.0f;
            if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT))
                refusal = BotOrder::Reason::Stunned;
            else if (distance > mine->Radius + me->GetSpeed(MOVE_RUN) * runSeconds)
                refusal = BotOrder::Reason::Range;
        }
    }

    // Accepted while it walks in; fired once it stands in the circle (the marked member at once).
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return {};
        BotOrder::Board& board = controller->OrderBoard();
        if (mine->State == BotOrder::OrderState::Issued || refusal != BotOrder::Reason::None)
            board.Ack(mine->Id, refusal, now);
        if (refusal == BotOrder::Reason::None && mine->State != BotOrder::OrderState::Fired && inside)
            controller->SoakLane().Fire(mine->Id, now);
        BotOrder::EmitChanges(board, me->GetMap());
    }
    // A bot that dies or loses its centre after accepting holds nothing; the controller's sweep closes the order.
    if (refusal != BotOrder::Reason::None || centreGone || !me->IsAlive())
        return false;

    if (_encounterSoakCaster != mine->Caster)
    {
        _encounterSoakCaster = mine->Caster;
        _encounterSoakMarked = mine->Centre;
        _encounterSoakMoveMs = 0;
        Unit const* const caster = ObjectAccessor::GetUnit(*me, mine->Caster);
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
        BotEvent("Combat", "encounter", "soak").Bot(me).UInt("encounter", policy ? policy->DungeonEncounterId : 0)
            .UInt("spell", mine->Spell).Str("caster", caster ? caster->GetName() : "")
            .Str("marked", centre->GetName()).Str("role", mine->Marked ? "marked" : "soaker").UInt("soaker_rank", mine->Rank)
            .Real("distance", distance).Real("radius", mine->Radius).Int("remaining_ms", BotOrder::Diff(mine->LandMs, now))
            .UInt("order_id", mine->Id).UInt("planned", mine->Planned).Emit();
    }

    if (mine->Marked)
    {
        // The marked member holds still so the soakers reach it.
        if (me->isMoving())
            me->StopMoving();
        return true;
    }
    MoveIntoSoak(centre, 1.5f, mine->Radius * 0.4f);
    return true;
}

bool BotAI::UpdateEncounterSoak()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterSoakStack);
    auto release = [this]()
    {
        _encounterSoakCaster.Clear();
        _encounterSoakMarked.Clear();
        _encounterSoakMoveMs = 0;
        return false;
    };

    Group* const group = me->GetGroup();
    if (!group)
        return release();
    // The controller's soak order decides, and refuses an order the bot cannot carry out; the bot's own choice below
    // runs only where no controller plans its party.
    if (Optional<bool> const ordered = ExecuteSoakOrder())
        return *ordered ? true : release();
    if (!me->IsAlive() || !me->IsInCombat())
        return release();

    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    if (!policy || policy->Soaks.empty())
        return release();

    for (BotEncounter::SoakRule const& rule : policy->Soaks)
    {
        // An areatrigger rule's circles are the controller's soak lane only.
        if (rule.AtAreaTrigger)
            continue;
        std::list<Creature*> found;
        BotPerf::Timed(BotPerf::Id::EncounterCasterScan, [&] { me->GetCreatureListWithEntryInGrid(found, rule.CasterEntry, EncounterSearchYards); });
        std::vector<std::pair<Creature*, int32>> casters;
        for (Creature* caster : found)
        {
            if (!caster->IsAlive())
                continue;
            Spell const* const spell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            if (spell && spell->GetSpellInfo()->Id == rule.CastSpell)
                casters.emplace_back(caster, spell->GetRemainingCastTime());
        }
        // Circles that overlap in time are soaked in the order they land: a member taken by an earlier circle is not
        // a candidate of a later one, so a second circle rising next to the first does not pull its soakers off it.
        std::sort(casters.begin(), casters.end(), [](auto const& a, auto const& b)
        {
            return a.second != b.second ? a.second < b.second : a.first->GetGUID() < b.first->GetGUID();
        });
        std::vector<Player*> taken;
        for (auto const& [caster, remainingMs] : casters)
        {
            Spell const* const spell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            if (rule.AtCaster)
            {
                // The circle is around the caster: the soakers are the alive non-tank members nearest it that no
                // earlier circle took.
                std::vector<std::pair<float, Player*>> candidates;
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || !member->IsAlive() || member->GetMap() != me->GetMap() || sBotLfgMgr->IsPartyTank(member)
                        || std::find(taken.begin(), taken.end(), member) != taken.end())
                        continue;
                    candidates.emplace_back(member->GetExactDist2d(caster), member);
                }
                std::sort(candidates.begin(), candidates.end(), [](auto const& a, auto const& b)
                {
                    return a.first != b.first ? a.first < b.first : a.second->GetGUID() < b.second->GetGUID();
                });
                TrimSoakers(candidates, rule.Soakers, remainingMs, rule.Radius);
                for (auto const& candidate : candidates)
                    taken.push_back(candidate.second);
                auto const it = std::find_if(candidates.begin(), candidates.end(), [this](auto const& c) { return c.second == me; });
                if (it == candidates.end())
                    continue;

                float const distance = me->GetExactDist2d(caster);
                if (_encounterSoakCaster != caster->GetGUID())
                {
                    _encounterSoakCaster = caster->GetGUID();
                    _encounterSoakMarked.Clear();
                    _encounterSoakMoveMs = 0;
                    BotEvent("Combat", "encounter", "soak").Bot(me).UInt("encounter", policy->DungeonEncounterId)
                        .UInt("spell", rule.CastSpell).Str("caster", caster->GetName()).Str("marked", "")
                        .Str("role", "soaker").UInt("soaker_rank", uint32(it - candidates.begin()) + 1)
                        .Real("distance", distance).Real("radius", rule.Radius).UInt("remaining_ms", uint32(std::max(remainingMs, 0)))
                        .UInt("circles", uint32(casters.size())).Emit();
                }

                MoveIntoSoak(caster, 2.0f, rule.Radius * 0.5f);
                return true;
            }

            Unit* const markedUnit = spell->m_targets.GetUnitTarget();
            Player* const marked = markedUnit ? markedUnit->ToPlayer() : nullptr;
            if (!marked || !marked->IsAlive() || marked->GetGroup() != group || marked->GetMap() != me->GetMap())
                continue;

            bool const isMarked = marked == me;
            uint32 rankOfMe = 0;
            if (!isMarked)
            {
                // The soakers: the alive non-tank members nearest the marked member.
                std::vector<std::pair<float, Player*>> candidates;
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || member == marked || !member->IsAlive() || member->GetMap() != me->GetMap()
                        || sBotLfgMgr->IsPartyTank(member))
                        continue;
                    candidates.emplace_back(member->GetExactDist2d(marked), member);
                }
                std::sort(candidates.begin(), candidates.end(), [](auto const& a, auto const& b)
                {
                    return a.first != b.first ? a.first < b.first : a.second->GetGUID() < b.second->GetGUID();
                });
                TrimSoakers(candidates, rule.Soakers, remainingMs, rule.Radius);
                auto const it = std::find_if(candidates.begin(), candidates.end(), [this](auto const& c) { return c.second == me; });
                if (it == candidates.end())
                    continue;
                rankOfMe = uint32(it - candidates.begin()) + 1;
            }

            float const distance = me->GetExactDist2d(marked);
            if (_encounterSoakCaster != caster->GetGUID() || _encounterSoakMarked != marked->GetGUID())
            {
                _encounterSoakCaster = caster->GetGUID();
                _encounterSoakMarked = marked->GetGUID();
                _encounterSoakMoveMs = 0;
                BotEvent("Combat", "encounter", "soak").Bot(me).UInt("encounter", policy->DungeonEncounterId)
                    .UInt("spell", rule.CastSpell).Str("caster", caster->GetName()).Str("marked", marked->GetName())
                    .Str("role", isMarked ? "marked" : "soaker").UInt("soaker_rank", rankOfMe)
                    .Real("distance", distance).Real("radius", rule.Radius).Emit();
            }

            if (isMarked)
            {
                // The marked member holds still so the soakers reach it.
                if (me->isMoving())
                    me->StopMoving();
                return true;
            }

            MoveIntoSoak(marked, 1.5f, rule.Radius * 0.4f);
            return true;
        }
    }

    return release();
}

namespace
{
    /// Whether (x, y) stands in a ground hazard of \a hazards for \a bot (front arcs and the encounter's own bosses
    /// are not counted: a boss's periodic aura is round the target every melee spot keeps).
    bool EncounterSpotInHazard(Player* bot, std::vector<BotHazard::Hazard> const& hazards, BotEncounter::Policy const* policy,
        float x, float y, float margin)
    {
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!hazard.Source || hazard.Frontal)
                continue;
            if (Creature const* const creature = hazard.Source->ToCreature(); creature && !hazard.HasPoint && policy
                && std::find(policy->BossEntries.begin(), policy->BossEntries.end(), creature->GetEntry()) != policy->BossEntries.end())
                continue;
            float cx = 0.0f;
            float cy = 0.0f;
            BotHazard::GetCentre(hazard, cx, cy);
            float const radius = hazard.Radius + bot->GetCombatReach() + (hazard.HasPoint ? 0.0f : hazard.Source->GetCombatReach());
            if (std::hypot(x - cx, y - cy) < radius + margin)
                return true;
        }
        return false;
    }

    /// The walking unit that carries a ground hazard: the hazard's own unit, or the unit an area trigger moves with (its
    /// target or caster standing on its centre); null for a hazard nothing carries.
    Unit const* EncounterHazardCarrier(BotHazard::Hazard const& hazard)
    {
        if (!hazard.Source || hazard.HasPoint)
            return nullptr;
        if (AreaTrigger const* const area = hazard.Source->ToAreaTrigger())
        {
            for (Unit const* const unit : { area->GetTarget(), area->GetCaster() })
                if (unit && unit->GetExactDist2d(area) <= 2.0f)
                    return unit->isMoving() ? unit : nullptr;
            return nullptr;
        }
        Unit const* const unit = hazard.Source->ToUnit();
        return unit && unit->isMoving() ? unit : nullptr;
    }

    /// The ground hazard of \a hazards whose area holds (x, y) for \a bot now or, for one a walking unit carries, at any
    /// half second of the way it walks on its current heading over the next \a aheadMs; null when none does.
    BotHazard::Hazard const* EncounterSpotHazardAhead(Player* bot, std::vector<BotHazard::Hazard> const& hazards,
        BotEncounter::Policy const* policy, float x, float y, uint32 aheadMs, float margin = 1.0f)
    {
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!hazard.Source || hazard.Frontal)
                continue;
            if (Creature const* const creature = hazard.Source->ToCreature(); creature && !hazard.HasPoint && policy
                && std::find(policy->BossEntries.begin(), policy->BossEntries.end(), creature->GetEntry()) != policy->BossEntries.end())
                continue;
            float cx = 0.0f;
            float cy = 0.0f;
            BotHazard::GetCentre(hazard, cx, cy);
            float const radius = hazard.Radius + bot->GetCombatReach() + (hazard.HasPoint ? 0.0f : hazard.Source->GetCombatReach()) + margin;
            if (std::hypot(x - cx, y - cy) < radius)
                return &hazard;
            Unit const* const carrier = EncounterHazardCarrier(hazard);
            if (!carrier)
                continue;
            float const speed = carrier->GetSpeed(carrier->IsWalking() ? MOVE_WALK : MOVE_RUN);
            float const heading = carrier->GetOrientation();
            for (uint32 ms = 500; ms <= aheadMs; ms += 500)
            {
                float const yd = speed * float(ms) / 1000.0f;
                if (std::hypot(x - (cx + std::cos(heading) * yd), y - (cy + std::sin(heading) * yd)) < radius)
                    return &hazard;
            }
        }
        return nullptr;
    }

    /// A member's role word for the encounter's lines.
    char const* EncounterRole(Player* bot)
    {
        if (sBotLfgMgr->IsPartyTank(bot))
            return "tank";
        if (sBotRotationMgr->IsPartyHealer(bot))
            return "healer";
        return BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee ? "melee" : "ranged";
    }
}

namespace
{
    /// How a movement ability carries the bot.
    enum class WalkAbilityKind : uint8
    {
        ForwardTeleport, // a teleport or dash along the bot's facing (Blink, Shimmer, Roll): faced to the destination, landing checked
        SelfSpeed,       // a speed aura on the bot (Ghost Wolf, Sprint, Body and Soul's Power Word: Shield)
        GroundSpeed,     // a ground effect at the bot's feet that speeds whoever enters it (Angelic Feather)
        TargetCharge,    // a charge or teleport to the walk's victim (Charge, Wild Charge, Shadowstep)
        PointLeap,       // a leap to a point (Heroic Leap, Infernal Strike): the walk's end, or the victim's side, landing checked
        GroupSpeed,      // a speed aura on the bot and the party round it (Stampeding Roar)
    };

    /// Who spends a row and on which walk.
    enum class WalkUse : uint8
    {
        Any,    // any bot but the party tank, on any walk of at least MinYd
        Melee,  // the same, and the party tank too when Tank is set (its approach walk to its victim only)
        Urgent, // only on an urgent walk (a sweeping beam that catches the bot at its run speed)
    };

    /// One movement ability players spend on a walk in a fight. A row is used on a walk of at least MinYd when the bot
    /// knows Spell (and NeedsSpell, a talent that gives Spell its speed), is in one of Forms (0: any), does not carry Aura,
    /// and the spell is ready. A row that costs a global cooldown (OutOfReach) is used only while the bot's victim is out
    /// of its reach (melee reach for a melee bot, cast reach otherwise), when the walk has nothing to hit anyway. A
    /// TargetCharge row is used only on a walk to the victim. On an urgent walk every usable row is used from
    /// URGENT_WALK_MIN_YD whatever the victim's reach. The first usable row in table order is cast.
    struct WalkAbility
    {
        uint32 Spell;
        WalkAbilityKind Kind;
        float MinYd;
        float RangeYd;
        uint32 Aura;
        uint32 NeedsSpell;
        bool OutOfReach;
        char const* Name;
        WalkUse Use = WalkUse::Any;
        bool Tank = false;
        uint64 Forms = 0;
    };
    constexpr float URGENT_WALK_MIN_YD = 4.0f;
    constexpr uint64 FORMS_CAT = uint64(1) << FORM_CAT_FORM;
    constexpr uint64 FORMS_CAT_BEAR = FORMS_CAT | (uint64(1) << FORM_BEAR_FORM);

    constexpr WalkAbility WalkAbilities[] =
    {
        { 212653, WalkAbilityKind::ForwardTeleport, 18.0f, 20.0f, 0,      0,     false, "Shimmer" },
        { 1953,   WalkAbilityKind::ForwardTeleport, 18.0f, 20.0f, 0,      0,     false, "Blink" },
        { 2645,   WalkAbilityKind::SelfSpeed,       20.0f, 0.0f,  2645,   0,     true,  "Ghost Wolf" },
        { 121536, WalkAbilityKind::GroundSpeed,     15.0f, 0.0f,  121557, 0,     false, "Angelic Feather" },
        { 17,     WalkAbilityKind::SelfSpeed,       15.0f, 0.0f,  65081,  64129, true,  "Power Word: Shield (Body and Soul)" },
        // Gap closers to the victim; Wild Charge is cast as its form's charge (`WalkAbilityCastSpell`).
        { 100,    WalkAbilityKind::TargetCharge,    8.0f,  0.0f,  0,      0,     false, "Charge",          WalkUse::Melee, true },
        { 102401, WalkAbilityKind::TargetCharge,    8.0f,  0.0f,  0,      0,     false, "Wild Charge",     WalkUse::Melee, true, FORMS_CAT_BEAR },
        { 36554,  WalkAbilityKind::TargetCharge,    8.0f,  0.0f,  0,      0,     false, "Shadowstep",      WalkUse::Melee },
        // Leaps to a point.
        { 6544,   WalkAbilityKind::PointLeap,       12.0f, 40.0f, 0,      0,     false, "Heroic Leap",     WalkUse::Melee, true },
        { 189110, WalkAbilityKind::PointLeap,       12.0f, 30.0f, 0,      0,     false, "Infernal Strike", WalkUse::Melee, true },
        // Speed and dashes, which cost no global cooldown or are cast only when there is nothing to hit.
        { 106898, WalkAbilityKind::GroupSpeed,      15.0f, 0.0f,  106898, 0,     true,  "Stampeding Roar", WalkUse::Melee, false, FORMS_CAT_BEAR },
        { 190784, WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  0,      0,     false, "Divine Steed",    WalkUse::Melee },
        { 2983,   WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  2983,   0,     false, "Sprint",          WalkUse::Melee },
        { 58875,  WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  58875,  0,     false, "Spirit Walk",     WalkUse::Melee },
        { 252216, WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  252216, 0,     true,  "Tiger Dash",      WalkUse::Melee, false, FORMS_CAT },
        { 1850,   WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  1850,   0,     true,  "Dash",            WalkUse::Melee, false, FORMS_CAT },
        { 48265,  WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  48265,  0,     false, "Death's Advance", WalkUse::Melee },
        { 195072, WalkAbilityKind::ForwardTeleport, 10.0f, 15.0f, 0,      0,     false, "Fel Rush",        WalkUse::Melee },
        { 115008, WalkAbilityKind::ForwardTeleport, 10.0f, 15.0f, 0,      0,     false, "Chi Torpedo",     WalkUse::Melee },
        { 109132, WalkAbilityKind::ForwardTeleport, 10.0f, 15.0f, 0,      0,     false, "Roll",            WalkUse::Melee },
        // The speed spells retail players cast to outrun a sweeping torrent.
        { 186257, WalkAbilityKind::SelfSpeed,       0.0f,  0.0f,  186257, 0,     false, "Aspect of the Cheetah", WalkUse::Urgent },
        { 358267, WalkAbilityKind::SelfSpeed,       0.0f,  0.0f,  358267, 0,     false, "Hover",                 WalkUse::Urgent },
        { 192063, WalkAbilityKind::ForwardTeleport, 0.0f,  15.0f, 0,      0,     false, "Gust of Wind",          WalkUse::Urgent },
    };
    constexpr uint8 WALK_ABILITY_COUNT = uint8(std::size(WalkAbilities));

    /// The spell a row casts in the bot's current form: Wild Charge is its cat or bear form charge; 0 when none.
    uint32 WalkAbilityCastSpell(Player const* bot, WalkAbility const& row)
    {
        if (row.Spell != 102401)
            return row.Spell;
        switch (bot->GetShapeshiftForm())
        {
            case FORM_CAT_FORM:  return 49376;
            case FORM_BEAR_FORM: return 16979;
            default:             return 0;
        }
    }

    /// The row whose spell (or form variant) \a spellId is; WALK_ABILITY_COUNT when none.
    uint8 WalkAbilityRowOf(uint32 spellId)
    {
        if (spellId == 49376 || spellId == 16979)
            spellId = 102401;
        else if (spellId == 77761)
            spellId = 106898;
        for (uint8 i = 0; i < WALK_ABILITY_COUNT; ++i)
            if (WalkAbilities[i].Spell == spellId)
                return i;
        return WALK_ABILITY_COUNT;
    }

    /// Whether the bot may spend \a row on this walk, whatever its length and landing: the row's use, the bot's role and
    /// form, a walk to the victim (\a chase) or to a point, an urgent walk, and for a global cooldown row the victim's reach.
    bool WalkAbilityApplies(Player* bot, WalkAbility const& row, bool tank, bool chase, bool urgent, bool outOfReach)
    {
        if (row.Use == WalkUse::Urgent && !urgent)
            return false;
        if (tank && (!row.Tank || !chase || urgent))
            return false;
        if (row.Kind == WalkAbilityKind::TargetCharge && !chase)
            return false;
        if (row.Forms && !(row.Forms & (uint64(1) << bot->GetShapeshiftForm())))
            return false;
        if (row.OutOfReach && !outOfReach && !urgent)
            return false;
        return true;
    }

    /// Whether the bot knows \a row and has it ready now (its cooldown or a charge, its aura not already on it).
    bool WalkAbilityReady(Player* bot, WalkAbility const& row)
    {
        if (!bot->HasSpell(row.Spell) || (row.NeedsSpell && !bot->HasSpell(row.NeedsSpell)) || (row.Aura && bot->HasAura(row.Aura)))
            return false;
        uint32 const cast = WalkAbilityCastSpell(bot, row);
        SpellInfo const* const info = cast ? sSpellMgr->GetSpellInfo(cast, bot->GetMap()->GetDifficultyID()) : nullptr;
        return info && bot->GetSpellHistory()->IsReady(info);
    }

    /// The victim is out of the bot's reach: melee reach for a melee bot, cast reach otherwise.
    bool WalkVictimOutOfReach(Player* bot)
    {
        Unit* const victim = bot->GetVictim();
        if (!victim)
            return true;
        if (BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee)
            return !bot->IsWithinMeleeRange(victim);
        return bot->GetExactDist(victim) - victim->GetCombatReach() > BotAI::PostureReach(bot, BotAI::CombatPosture::Ranged);
    }

    char const* WalkAbilityKindName(WalkAbilityKind kind)
    {
        switch (kind)
        {
            case WalkAbilityKind::ForwardTeleport: return "forward_teleport";
            case WalkAbilityKind::SelfSpeed:       return "self_speed";
            case WalkAbilityKind::TargetCharge:    return "target_charge";
            case WalkAbilityKind::PointLeap:       return "point_leap";
            case WalkAbilityKind::GroupSpeed:      return "group_speed";
            default:                               return "ground_speed";
        }
    }

    constexpr float FIGHT_WALK_MIN_YD = 10.0f;
    constexpr uint32 FIGHT_WALK_STILL_MS = 600;

    /// Why a moving tick of a fight walk did not ask the table: a chase or follow already within melee reach of its target
    /// (or no target), its gap and spline both under FIGHT_WALK_MIN_YD, another generator's spline (and its walk's target)
    /// ending under that, a finalized spline, or a moved tick with no moving flag (a knockback, a teleport).
    enum class FightWalkNoAsk : uint8 { InReach, GapShort, LegShort, SplineDone, NotMoving };

    /// The walk left on the bot's movespline: to its current point, then along its points to the end.
    float SplineLeftYd(Player const* bot)
    {
        Movement::MoveSpline const* const spline = bot->movespline.get();
        if (spline->Finalized() || !spline->Initialized())
            return 0.0f;
        auto const& points = spline->GetPathPoints();
        G3D::Vector3 const end = spline->FinalDestination();
        G3D::Vector3 prev = spline->CurrentDestination();
        float left = bot->GetExactDist2d(prev.x, prev.y);
        std::size_t next = 0;
        while (next < points.size() && (points[next] - prev).squaredLength() >= 0.01f)
            ++next;
        for (std::size_t i = next + 1; i < points.size(); ++i)
        {
            left += std::hypot(points[i].x - prev.x, points[i].y - prev.y);
            prev = points[i];
            if ((points[i] - end).squaredLength() < 0.01f)
                break;
        }
        return left;
    }
}

void BotAI::NoteWalkWhy(char const* why)
{
    _walkWhy = why;
    _walkWhyMs = getMSTime();
    if (!_walkWhyMs)
        _walkWhyMs = 1;
}

void BotAI::NoteWalkSkip(uint8 row, char const* reason, float yd)
{
    if (row >= _walkSkip.size())
        return;
    // A reason that says the walk was not one for the row (too short, the victim beyond the row's range, a walk the row is
    // not for) gives way to any other; among reasons of one sort, the call with the most walk left wins.
    auto const weak = [](char const* r)
    {
        return !strcmp(r, "short") || !strcmp(r, "range_far") || !strcmp(r, "not_applicable");
    };
    if (char const* const had = _walkSkip[row])
        if ((weak(reason) && !weak(had)) || (weak(reason) == weak(had) && yd < _walkSkipYd[row]))
            return;
    _walkSkip[row] = reason;
    _walkSkipYd[row] = yd;
}

void BotAI::NoteWalkGate(char const* reason)
{
    _walkGate = reason;
}

void BotAI::ResetWalkNotes()
{
    _walkSkip.fill(nullptr);
    _walkSkipYd.fill(0.0f);
    _walkGate = nullptr;
    _walkCalls = 0;
    _walkMaxYd = 0.0f;
    _walkMaxChaseYd = 0.0f;
    _walkMaxLeftYd = 0.0f;
}

void BotAI::NoteWalkCast(uint32 spellId)
{
    uint8 const row = WalkAbilityRowOf(spellId);
    if (row >= WALK_ABILITY_COUNT)
        return;
    if (_fightWalk.Active)
    {
        if (std::find(_fightWalk.Used.begin(), _fightWalk.Used.end(), row) == _fightWalk.Used.end())
            _fightWalk.Used.push_back(row);
        return;
    }
    _walkPreCastRow = row;
    _walkPreCastMs = getMSTime();
}

void BotAI::UpdateFightWalk(uint32 now)
{
    bool const fighting = me->IsAlive() && me->IsInCombat() && !me->IsMounted() && !me->GetVehicle() && !me->IsBeingTeleported();
    if (!_fightWalk.Active)
    {
        if (!fighting || !me->isMoving())
            return;
        _fightWalk = FightWalk();
        _fightWalk.Active = true;
        _fightWalk.StartMs = now;
        _fightWalk.LastMoveMs = now;
        _fightWalk.LastX = me->GetPositionX();
        _fightWalk.LastY = me->GetPositionY();
        bool const chaseGen = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
        bool const whyFresh = _walkWhyMs && getMSTimeDiff(_walkWhyMs, now) <= 1500;
        _fightWalk.Why = chaseGen ? std::string("chase") : whyFresh ? _walkWhy : std::string("move");
        _fightWalk.Chase = chaseGen || _fightWalk.Why.compare(0, 5, "chase") == 0;
        _fightWalk.Urgent = _fightWalk.Why == "sweep_outrun";
        if (!_walkSkipMs || getMSTimeDiff(_walkSkipMs, now) > 1500)
            ResetWalkNotes();
        bool const tank = sBotLfgMgr->IsPartyTank(me);
        bool const outOfReach = WalkVictimOutOfReach(me);
        for (uint8 i = 0; i < WALK_ABILITY_COUNT; ++i)
            if (WalkAbilityApplies(me, WalkAbilities[i], tank, _fightWalk.Chase, _fightWalk.Urgent, outOfReach)
                && WalkAbilityReady(me, WalkAbilities[i]))
                _fightWalk.Ready.push_back(i);
        if (_walkPreCastRow < WALK_ABILITY_COUNT && getMSTimeDiff(_walkPreCastMs, now) <= 1000)
            _fightWalk.Used.push_back(_walkPreCastRow);
        _walkPreCastRow = 0xFF;
        return;
    }
    if (!fighting)
    {
        EndFightWalk(now, "combat_end");
        return;
    }
    float const step = std::hypot(me->GetPositionX() - _fightWalk.LastX, me->GetPositionY() - _fightWalk.LastY);
    // A teleport within the fight (Blink, Shadowstep, a leap) is walked distance; a map-scale jump is not.
    if (step < 60.0f)
        _fightWalk.Yd += step;
    _fightWalk.LastX = me->GetPositionX();
    _fightWalk.LastY = me->GetPositionY();
    if (me->isMoving() || step > 0.05f)
        _fightWalk.LastMoveMs = now;
    else if (getMSTimeDiff(_fightWalk.LastMoveMs, now) >= FIGHT_WALK_STILL_MS)
    {
        EndFightWalk(now, "stood");
        return;
    }
    // A walk spends a ready ability on the way (`UseWalkAbility`) every tick, whichever layer gave the order: a chase of an
    // enemy toward it (the engage, a dungeon pull, a restored band, the posture chase), a follow toward the unit followed,
    // any other walk toward the end of its spline; a layer that asked only when it gave the order may have met the global
    // cooldown of the rotation's last cast.
    // A moving tick that does not ask says why (`FightWalkNoAsk`): the fight_walk line of a walk no layer asked on names it.
    MotionMaster* const motion = me->GetMotionMaster();
    MovementGeneratorType const type = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    auto noAsk = [&](FightWalkNoAsk why)
    {
        ++_fightWalk.NoAsk[uint8(why)];
        _fightWalk.NoAskGen = uint8(type);
    };
    if (!me->isMoving())
    {
        if (step > 0.05f)
            noAsk(FightWalkNoAsk::NotMoving);
        return;
    }
    std::string const why = _fightWalk.Chase ? std::string("move") : _fightWalk.Why;
    if (type == CHASE_MOTION_TYPE || type == FOLLOW_MOTION_TYPE)
    {
        AbstractFollower const* const follower = dynamic_cast<AbstractFollower const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
        Unit* const target = follower ? follower->GetTarget() : nullptr;
        if (!target || !target->IsInWorld() || me->IsWithinMeleeRange(target))
            noAsk(FightWalkNoAsk::InReach);
        else if (std::max(me->GetExactDist2d(target) - target->GetCombatReach(), SplineLeftYd(me)) < FIGHT_WALK_MIN_YD)
            noAsk(FightWalkNoAsk::GapShort);
        else if (type == CHASE_MOTION_TYPE && me->IsValidAttackTarget(target))
            UseWalkAbility(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase", false, target);
        else
            UseWalkAbility(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), why.c_str(), _fightWalk.Urgent);
        return;
    }
    if (me->movespline->Finalized())
    {
        noAsk(FightWalkNoAsk::SplineDone);
        return;
    }
    // A walk of short legs (path corners, follow stops) toward a farther target asks toward that target.
    G3D::Vector3 const dest = me->movespline->FinalDestination();
    float tx = dest.x;
    float ty = dest.y;
    float tz = dest.z;
    if (me->GetExactDist2d(tx, ty) < FIGHT_WALK_MIN_YD)
        BotSteer::GetWalkTarget(me->GetGUID(), dest, tx, ty, tz);
    if (me->GetExactDist2d(tx, ty) < FIGHT_WALK_MIN_YD)
    {
        noAsk(FightWalkNoAsk::LegShort);
        return;
    }
    UseWalkAbility(tx, ty, tz, why.c_str(), _fightWalk.Urgent);
}

void BotAI::EndFightWalk(uint32 now, char const* how)
{
    FightWalk const walk = std::move(_fightWalk);
    _fightWalk = FightWalk();
    std::array<char const*, 32> const skip = _walkSkip;
    std::array<float, 32> const skipYd = _walkSkipYd;
    char const* const gate = _walkGate;
    uint32 const calls = _walkCalls;
    float const maxYd = _walkMaxYd;
    float const maxChaseYd = _walkMaxChaseYd;
    float const maxLeftYd = std::max(_walkMaxLeftYd, _walkMaxYd);
    ResetWalkNotes();
    _walkSkipMs = 0;
    if (walk.Yd < FIGHT_WALK_MIN_YD)
        return;
    uint32 const walkMs = getMSTimeDiff(walk.StartMs, walk.LastMoveMs ? walk.LastMoveMs : now);
    std::string readyUnused;
    std::string unusedWhy;
    uint32 readyUnusedN = 0;
    for (uint8 row : walk.Ready)
    {
        if (std::find(walk.Used.begin(), walk.Used.end(), row) != walk.Used.end())
            continue;
        // A row the walk was too short for was not owed.
        if (!walk.Urgent && walk.Yd < WalkAbilities[row].MinYd)
            continue;
        if (!readyUnused.empty())
            readyUnused += ',';
        readyUnused += WalkAbilities[row].Name;
        ++readyUnusedN;
        // Why the row stayed unused: the last reason `UseWalkAbility` passed over it, else why it returned before the
        // table, else that no layer asked it on this walk.
        if (!unusedWhy.empty())
            unusedWhy += ',';
        unusedWhy += WalkAbilities[row].Name;
        unusedWhy += ':';
        unusedWhy += skip[row] ? skip[row] : gate ? gate : calls ? "not_reached" : "no_call";
        if (skip[row])
            unusedWhy += Trinity::StringFormat("@{:.0f}", skipYd[row]);
    }
    // A ready row is owed when some call on the walk had at least the row's minimum left: the gap or the walk's end for a
    // gap closer, dash or leap (toward the victim for a charge), the spline's walk left for a speed row.
    std::string owed;
    uint32 owedN = 0;
    for (uint8 row : walk.Ready)
    {
        WalkAbility const& r = WalkAbilities[row];
        bool const speed = r.Kind == WalkAbilityKind::SelfSpeed || r.Kind == WalkAbilityKind::GroupSpeed
            || r.Kind == WalkAbilityKind::GroundSpeed;
        float const had = speed ? maxLeftYd : r.Kind == WalkAbilityKind::TargetCharge ? maxChaseYd : maxYd;
        if (had < (walk.Urgent ? std::min(r.MinYd, URGENT_WALK_MIN_YD) : r.MinYd))
            continue;
        if (!owed.empty())
            owed += ',';
        owed += r.Name;
        ++owedN;
    }
    std::string noAsk;
    static char const* const NoAskNames[] = { "in_reach", "gap_short", "leg_short", "spline_done", "not_moving" };
    for (uint8 i = 0; i < walk.NoAsk.size(); ++i)
        if (walk.NoAsk[i])
            noAsk += Trinity::StringFormat("{}{}:{}", noAsk.empty() ? "" : ",", NoAskNames[i], walk.NoAsk[i]);
    std::string used;
    for (uint8 row : walk.Used)
    {
        if (!used.empty())
            used += ',';
        used += WalkAbilities[row].Name;
    }
    std::string const spec = BotRotationMgr::GetSpecName(uint32(me->GetPrimarySpecialization()));
    char const* const role = EncounterRole(me);
    BotEvent("Combat", "encounter", "walk").Bot(me).UInt("class", me->GetClass()).Str("spec", spec).Str("role", role)
        .Str("why", walk.Why).Bool("chase", walk.Chase).Bool("urgent", walk.Urgent).Real("walk_yd", walk.Yd)
        .Real("walk_s", walkMs / 1000.0).Str("ready_unused", readyUnused).UInt("ready_unused_n", readyUnusedN)
        .Str("used", used).Str("end", how).Str("unused_why", unusedWhy).UInt("calls", calls).Str("owed", owed).UInt("owed_n", owedN)
        .Real("max_yd", maxYd).Real("max_left_yd", maxLeftYd).Str("no_ask", noAsk).UInt("no_ask_gen", walk.NoAskGen).Emit();
    TC_LOG_INFO("bots", "Bot '{}' fight_walk class {} spec {} role {} why {} yd {:.1f} s {:.2f} ready_unused [{}] used [{}] end {} map {} unused_why [{}] calls {} owed [{}] max_yd {:.1f} no_ask [{}] gen {}",
        me->GetName(), uint32(me->GetClass()), spec, role, walk.Why, walk.Yd, walkMs / 1000.0, readyUnused, used, how, me->GetMapId(),
        unusedWhy, calls, owed, maxYd, noAsk, uint32(walk.NoAskGen));
}

uint8 BotAI::UseWalkAbility(float x, float y, float z, char const* why, bool urgent, Unit* target)
{
    BotPerf::Scope const perf(BotPerf::Id::WalkAbility);
    NoteWalkWhy(why);
    uint32 const now = getMSTime();
    _walkSkipMs = now ? now : 1;
    ++_walkCalls;
    // At most one attempt a second: a walk re-issued every tick asks once.
    constexpr uint32 WalkAbilityRetryMs = 1000;
    if (!me->IsAlive() || me->IsMounted() || me->GetVehicle() || me->IsBeingTeleported())
    {
        NoteWalkGate("unable");
        return 0;
    }
    bool const tank = sBotLfgMgr->IsPartyTank(me);
    // A melee bot's walk to a point beside its victim (a melee stand, a chase that a layer goes on with as point orders) is
    // a walk to the victim: the gap closers apply to it.
    if (!target && !urgent && !tank && (!strcmp(why, "move") || !strcmp(why, "melee") || !strcmp(why, "reach"))
        && ResolveCombatPosture(me) == CombatPosture::Melee)
        if (Unit* const victim = me->GetVictim())
            if (victim->IsInWorld() && victim->IsInCombat() && me->IsValidAttackTarget(victim)
                && victim->GetExactDist2d(x, y) <= victim->GetCombatReach() + me->GetMeleeRange(victim) + 2.0f)
            {
                target = victim;
                x = victim->GetPositionX();
                y = victim->GetPositionY();
                z = victim->GetPositionZ();
            }
    // The tank spends a row only on its approach to its victim: on a walk to a point (a hazard escape) it would drag the
    // boss through the raid. Another bot closes only on an enemy already in the fight.
    if (char const* const gate = target ? (tank ? nullptr : !me->IsInCombat() ? "bot_out_of_combat"
            : !target->IsInCombat() ? "victim_out_of_combat" : nullptr)
        : tank ? "tank_point" : !me->IsInCombat() ? "bot_out_of_combat" : nullptr)
    {
        NoteWalkGate(gate);
        return 0;
    }
    bool const chase = target != nullptr;
    // A walk to the victim is as long as the gap to its melee edge. A speed spell is worth the walk the bot has left on
    // its spline when that is longer (a chase round the victim to its back).
    float const yd = chase ? std::max(0.0f, me->GetExactDist2d(target) - target->GetCombatReach() - me->GetCombatReach())
        : me->GetExactDist2d(x, y);
    float const walkLeft = me->isMoving() ? std::max(yd, SplineLeftYd(me)) : yd;
    _walkMaxYd = std::max(_walkMaxYd, yd);
    _walkMaxLeftYd = std::max(_walkMaxLeftYd, walkLeft);
    if (chase)
        _walkMaxChaseYd = std::max(_walkMaxChaseYd, yd);
    if (me->HasUnitState(UNIT_STATE_CASTING))
    {
        NoteWalkGate("casting");
        return 0;
    }
    if (_walkAbilityMs && getMSTimeDiff(_walkAbilityMs, now) < WalkAbilityRetryMs)
        return 0;
    // A victim off its floor is not jumped to: one that hovers or stands perched over the floor under it (the bot would
    // land in the air beside it). A charge or teleport to a victim standing on a floor lands on that floor; a dash or leap
    // toward a victim on another level (a ledge above or below) has its landing checked (floor, sight, a walk about as long
    // as the jump). Read once, for the first row that gets that far.
    int8 hoverState = -1;
    auto victimOffFloor = [&]() -> char const*
    {
        if (!chase)
            return nullptr;
        if (hoverState >= 0)
            return hoverState ? "off_floor_hover" : nullptr;
        float under = target->GetPositionZ() + 0.5f;
        me->UpdateAllowedPositionZ(target->GetPositionX(), target->GetPositionY(), under);
        hoverState = target->GetPositionZ() - under > 3.0f ? 1 : 0;
        if (!hoverState)
            return nullptr;
        _walkAbilityMs = now ? now : 1;
        BotEvent("Combat", "encounter", "move_ability").Bot(me).Str("why", why).Str("result", "off_floor_hover").UInt("entry", target->GetEntry())
            .Real("victim_z", target->GetPositionZ()).Real("floor_z", under).Real("bot_z", me->GetPositionZ())
            .Real("gap_yd", me->GetExactDist2d(target)).Emit();
        return "off_floor_hover";
    };
    bool const outOfReach = chase || WalkVictimOutOfReach(me);
    float const angle = chase ? me->GetAbsoluteAngle(target) : me->GetAbsoluteAngle(x, y);
    // The walk's navmesh path, computed once for the first teleport or leap considered: a dash or leap is aimed along it
    // (the point it reaches after the jump's length), not straight at the walk's end round a corner.
    bool pathDone = false;
    Movement::PointsArray pathPoints;
    float pathYd = 0.0f;
    auto aimAlongPath = [&](float along, float& ax, float& ay)
    {
        ax = me->GetPositionX() + std::cos(angle) * along;
        ay = me->GetPositionY() + std::sin(angle) * along;
        if (pathPoints.size() < 2)
            return;
        float left = along;
        for (std::size_t i = 1; i < pathPoints.size(); ++i)
        {
            G3D::Vector3 const& a = pathPoints[i - 1];
            G3D::Vector3 const& b = pathPoints[i];
            float const seg = std::hypot(b.x - a.x, b.y - a.y);
            if (seg >= left && seg > 0.0f)
            {
                ax = a.x + (b.x - a.x) * (left / seg);
                ay = a.y + (b.y - a.y) * (left / seg);
                return;
            }
            left -= seg;
        }
        ax = pathPoints.back().x;
        ay = pathPoints.back().y;
    };
    for (uint8 i = 0; i < WALK_ABILITY_COUNT; ++i)
    {
        WalkAbility const& row = WalkAbilities[i];
        if (!WalkAbilityApplies(me, row, tank, chase, urgent, outOfReach))
        {
            NoteWalkSkip(i, "not_applicable", yd);
            continue;
        }
        bool const speed = row.Kind == WalkAbilityKind::SelfSpeed || row.Kind == WalkAbilityKind::GroupSpeed
            || row.Kind == WalkAbilityKind::GroundSpeed;
        if ((speed ? walkLeft : yd) < (urgent ? std::min(row.MinYd, URGENT_WALK_MIN_YD) : row.MinYd))
        {
            NoteWalkSkip(i, "short", speed ? walkLeft : yd);
            continue;
        }
        if (!WalkAbilityReady(me, row))
        {
            NoteWalkSkip(i, "not_ready", yd);
            continue;
        }
        // A speed spell on a bot already well sped up (another speed spell; not a form's own speed, Cat Form's 30%) is spent
        // for nothing.
        if ((row.Kind == WalkAbilityKind::SelfSpeed || row.Kind == WalkAbilityKind::GroupSpeed) && me->GetSpeedRate(MOVE_RUN) >= 1.5f)
        {
            NoteWalkSkip(i, "sped_up", yd);
            continue;
        }
        // The global cooldown needs only the cast spell: read before the off-floor read and the path.
        uint32 const castId = WalkAbilityCastSpell(me, row);
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(castId, me->GetMap()->GetDifficultyID());
        if (!info || me->GetSpellHistory()->HasGlobalCooldown(info))
        {
            NoteWalkSkip(i, "gcd", yd);
            continue;
        }
        if (row.Kind == WalkAbilityKind::TargetCharge || row.Kind == WalkAbilityKind::PointLeap
            || row.Kind == WalkAbilityKind::ForwardTeleport)
            if (char const* const off = victimOffFloor())
            {
                NoteWalkSkip(i, off, yd);
                continue;
            }
        bool const jump = row.Kind == WalkAbilityKind::ForwardTeleport || row.Kind == WalkAbilityKind::PointLeap;
        // A dash of fixed length on a walk to the victim shorter than the dash by more than 5 yd would carry the bot well
        // past it; that needs no path.
        if (row.Kind == WalkAbilityKind::ForwardTeleport && !urgent && chase && yd < row.RangeYd - 5.0f)
        {
            NoteWalkSkip(i, "dash_long", yd);
            continue;
        }
        if (jump && !pathDone)
        {
            pathDone = true;
            BotPerf::CountActed(BotPerf::Id::WalkAbility);
            PathGenerator path(me);
            path.CalculatePath(x, y, z, false);
            if (!(path.GetPathType() & PATHFIND_NOPATH))
            {
                pathPoints = path.GetPath();
                for (std::size_t p = 1; p < pathPoints.size(); ++p)
                    pathYd += std::hypot(pathPoints[p].x - pathPoints[p - 1].x, pathPoints[p].y - pathPoints[p - 1].y);
            }
        }
        // The same on a walk to a point, along its path.
        if (row.Kind == WalkAbilityKind::ForwardTeleport && !urgent && !chase
            && (pathPoints.size() >= 2 ? pathYd : yd) < row.RangeYd - 5.0f)
        {
            NoteWalkSkip(i, "dash_long", yd);
            // The path was read for this call: the next is a second away, as after a refused landing.
            _walkAbilityMs = now ? now : 1;
            continue;
        }
        if (row.Kind == WalkAbilityKind::TargetCharge)
        {
            float const dist = me->GetExactDist(target) - target->GetCombatReach() - me->GetCombatReach();
            // Where it lands: behind the victim for Shadowstep, at its near side for a charge; not in the fight's no-go disk.
            float const landAngle = row.Spell == 36554 ? target->GetOrientation() + float(M_PI) : target->GetAbsoluteAngle(me);
            float const landX = target->GetPositionX() + std::cos(landAngle) * target->GetCombatReach();
            float const landY = target->GetPositionY() + std::sin(landAngle) * target->GetCombatReach();
            BotEncounter::NoGo noGo;
            char const* const refusedCharge = dist > info->GetMaxRange(false, me) ? "range_far"
                : dist < info->GetMinRange(false) ? "range_near" : !me->IsWithinLOSInMap(target) ? "los"
                : !me->IsValidAttackTarget(target) ? "invalid_target"
                : BotEncounter::ActiveNoGo(me, noGo) && BotEncounter::InsideNoGo(noGo, landX, landY, me->GetCombatReach()) ? "landing_no_go"
                : nullptr;
            if (refusedCharge)
            {
                NoteWalkSkip(i, refusedCharge, yd);
                continue;
            }
        }
        char const* refused = nullptr;
        float lx = 0.0f;
        float ly = 0.0f;
        float lz = 0.0f;
        float aim = angle;
        if (jump)
        {
            // The landing: on the floor, in sight, outside the fight's no-go disk and its ground hazards, and reached by a
            // walk about as long as the jump (not a ledge or a wall's far side). A teleport lands RangeYd along the
            // direction to the path's point RangeYd on; a leap lands on the path at the walk's end (the victim's near
            // side on a walk to it), or RangeYd along it.
            float reach = row.RangeYd;
            float ax = 0.0f;
            float ay = 0.0f;
            if (row.Kind == WalkAbilityKind::PointLeap)
            {
                float const toEnd = chase ? me->GetExactDist2d(target) - target->GetCombatReach() - 1.0f
                    : (pathPoints.size() >= 2 ? pathYd : yd);
                reach = std::min(std::max(0.0f, toEnd), row.RangeYd * 0.9f);
                aimAlongPath(reach, ax, ay);
                lx = ax;
                ly = ay;
                aim = me->GetAbsoluteAngle(ax, ay);
                reach = std::max(0.1f, me->GetExactDist2d(ax, ay));
            }
            else
            {
                aimAlongPath(reach, ax, ay);
                if (me->GetExactDist2d(ax, ay) > 1.0f)
                    aim = me->GetAbsoluteAngle(ax, ay);
                lx = me->GetPositionX() + std::cos(aim) * reach;
                ly = me->GetPositionY() + std::sin(aim) * reach;
            }
            lz = EncounterSpotFloor(me, lx, ly);
            BotEncounter::NoGo noGo;
            bool const noGoOn = BotEncounter::ActiveNoGo(me, noGo);
            if (!me->IsWithinLOS(lx, ly, lz + 2.0f))
                refused = "landing_los";
            else if (noGoOn && BotEncounter::InsideNoGo(noGo, lx, ly, me->GetCombatReach() + 1.0f))
                refused = "landing_no_go";
            else if (EncounterSpotHazardAhead(me, BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE), noGoOn ? noGo.Rule : nullptr, lx, ly, 3000))
                refused = "landing_hazard";
            else
            {
                PathGenerator path(me);
                path.CalculatePath(lx, ly, lz, false);
                if ((path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)) || path.GetPathLength() > reach * 1.3f + 2.0f)
                    refused = "landing_path";
            }
        }
        if (refused)
        {
            NoteWalkSkip(i, refused, yd);
            _walkAbilityMs = now ? now : 1;
            BotEvent("Combat", "encounter", "move_ability").Bot(me).UInt("spell", row.Spell).Str("name", row.Name)
                .Str("kind", WalkAbilityKindName(row.Kind)).Str("why", why).Real("walk_yd", yd).Str("result", refused).Emit();
            continue;
        }
        _walkAbilityMs = now ? now : 1;
        if (row.Kind == WalkAbilityKind::ForwardTeleport)
        {
            if (me->isMoving())
                me->StopMoving();
            me->SetOrientation(aim);
            me->SetFacingTo(aim);
        }
        SpellCastResult result;
        switch (row.Kind)
        {
            case WalkAbilityKind::GroundSpeed:  result = me->CastSpell(me->GetPosition(), castId, CastSpellExtraArgs()); break;
            case WalkAbilityKind::PointLeap:    result = me->CastSpell(Position(lx, ly, lz), castId, CastSpellExtraArgs()); break;
            case WalkAbilityKind::TargetCharge: result = me->CastSpell(target, castId, CastSpellExtraArgs()); break;
            default:                            result = me->CastSpell(me, castId, CastSpellExtraArgs()); break;
        }
        BotEvent("Combat", "encounter", "move_ability").Bot(me).UInt("spell", castId).Str("name", row.Name)
            .Str("kind", WalkAbilityKindName(row.Kind)).Str("why", why).Real("walk_yd", yd).Bool("urgent", urgent)
            .Bool("victim_out_of_reach", outOfReach).Bool("tank", tank).Str("result", result == SPELL_CAST_OK ? "ok" : "refused")
            .UInt("cast_result", uint32(result)).Emit();
        if (result != SPELL_CAST_OK)
        {
            NoteWalkSkip(i, "cast_refused", yd);
            continue;
        }
        TC_LOG_INFO("bots", "Bot '{}' walk_ability {} ({}) kind {} why {} walk_yd {:.1f} tank {}", me->GetName(), row.Name, castId,
            WalkAbilityKindName(row.Kind), why, yd, tank ? 1 : 0);
        bool const moved = row.Kind == WalkAbilityKind::ForwardTeleport || row.Kind == WalkAbilityKind::PointLeap
            || row.Kind == WalkAbilityKind::TargetCharge;
        return moved ? 2 : 1;
    }
    return 0;
}

bool BotAI::UsePullWalkAbility(Player* bot, Unit* target)
{
    BotAI* const ai = bot && target ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai || !sBotLfgMgr->IsPartyTank(bot) || bot->IsWithinMeleeRange(target)
        || bot->GetExactDist2d(target) - target->GetCombatReach() < FIGHT_WALK_MIN_YD)
        return false;
    return ai->UseWalkAbility(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "pull", false, target) == 2;
}

void BotAI::EncounterMoveTo(float x, float y, float z, char const* why, bool hazards)
{
    // The owner of the encounter's move, by its kind.
    MoveOwner const owner = !strcmp(why, "walk_out") ? MoveOwner::WalkOut : !strcmp(why, "arena") ? MoveOwner::Arena
        : !strcmp(why, "taunt_return") || !strcmp(why, "taunt_close") ? MoveOwner::TankSwap : MoveOwner::Stand;
    if (!MayMove(owner, why))
        return;
    uint32 const now = getMSTime();
    float tx = x;
    float ty = y;
    // Round the no-go disk and the fight's ground hazards; a waypoint under the bot is no walk (`StandWalkDest`).
    StandWalkDest(me, tx, ty, z, hazards);
    // An announced line or cone with no way round: the walk waits where it stands until it has landed.
    if (me->GetExactDist2d(tx, ty) < 1.0f && BotEncounter::FrontShapeHeld(me))
    {
        if (me->isMoving() && _encounterMoveGen
            && me->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE) == _encounterMoveGen)
            me->StopMoving();
        return;
    }
    bool const samePoint = std::hypot(tx - _encounterMoveX, ty - _encounterMoveY) < 1.0f;
    // A move of this layer still under way is not re-issued at once; one another layer replaced (a chase) is.
    bool const oursActive = _encounterMoveGen && me->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE) == _encounterMoveGen;
    if (me->isMoving() && _encounterMoveMs && oursActive)
    {
        uint32 const since = getMSTimeDiff(_encounterMoveMs, now);
        if (since < (samePoint ? 1500u : 400u))
            return;
    }

    // A movement ability on a walk long enough for it; a teleport issues the walk again from where it lands.
    if (UseWalkAbility(tx, ty, z, why) == 2)
        return;

    MotionMaster* const motion = me->GetMotionMaster();
    // How the previous order fared: whether its generator is still the active one and how far the bot went since.
    MovementGenerator const* const activeBefore = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    MovementGeneratorType const activeTypeBefore = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    bool const movingBefore = me->isMoving();
    uint32 const prevOrderMs = _encounterMoveMs;
    // A cast that holds the bot in place gives way to the move.
    bool const interrupted = me->IsMovementPreventedByCasting();
    if (interrupted)
    {
        Spell const* const generic = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        Spell const* const channel = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        Spell const* const stopped = generic ? generic : channel;
        BotEvent("Combat", "encounter", "move_interrupt").Bot(me).Str("why", why)
            .UInt("spell", stopped ? stopped->GetSpellInfo()->Id : 0).Bool("channel", !generic && channel).Emit();
        me->InterruptNonMeleeSpells(false);
    }
    _encounterMoveMs = now ? now : 1;
    _encounterMoveX = tx;
    _encounterMoveY = ty;
    _meleeChaseGenerator = nullptr;
    motion->MovePoint(0, tx, ty, z, true);

    MovementGenerator const* const installed = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    if (!_encounterMoveLogMs || getMSTimeDiff(_encounterMoveLogMs, now) >= 1000)
    {
        _encounterMoveLogMs = now ? now : 1;
        PathGenerator path(me);
        bool const pathOk = path.CalculatePath(tx, ty, z, false);
        Movement::PointsArray const& points = path.GetPath();
        float pathYd = 0.0f;
        for (std::size_t i = 1; i < points.size(); ++i)
            pathYd += (points[i] - points[i - 1]).length();
        float const pathEndYd = points.empty() ? -1.0f : std::hypot(points.back().x - tx, points.back().y - ty);
        G3D::Vector3 const splineEnd = me->movespline->FinalDestination();
        BotEvent("Combat", "encounter", "move").Bot(me).Str("why", why).Real("spot_x", x).Real("spot_y", y)
            .Real("dest_x", tx).Real("dest_y", ty).Real("dest_z", z).Bool("detoured", std::hypot(tx - x, ty - y) > 0.1f)
            .Real("dest_yd", me->GetExactDist2d(tx, ty)).Real("spot_yd", me->GetExactDist2d(x, y))
            .UInt("active_type", uint32(motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE)))
            .Bool("installed", installed && installed != activeBefore).Bool("finalized", me->movespline->Finalized())
            .Int("spline_ms", me->movespline->Duration())
            .Real("spline_end_yd", me->movespline->Finalized() ? -1.0f : me->GetExactDist2d(splineEnd.x, splineEnd.y))
            .Bool("path_ok", pathOk).UInt("path_type", uint32(path.GetPathType())).UInt("path_points", uint32(points.size()))
            .Real("path_yd", pathYd).Real("path_end_dest_yd", pathEndYd)
            .UInt("prev_active_type", uint32(activeTypeBefore)).Bool("prev_ours", activeBefore && activeBefore == _encounterMoveGen)
            .Bool("moving_before", movingBefore).UInt("prev_order_ms", prevOrderMs ? getMSTimeDiff(prevOrderMs, now) : 0)
            .Real("moved_since_yd", std::hypot(me->GetPositionX() - _encounterMoveFromX, me->GetPositionY() - _encounterMoveFromY))
            .Bool("cast_interrupted", interrupted)
            .Bool("rooted", me->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED) || me->HasAuraType(SPELL_AURA_MOD_ROOT) || me->HasAuraType(SPELL_AURA_MOD_ROOT_2))
            .Bool("casting", me->HasUnitState(UNIT_STATE_CASTING)).Emit();
        _encounterMoveFromX = me->GetPositionX();
        _encounterMoveFromY = me->GetPositionY();
    }
    _encounterMoveGen = installed;
}

void BotAI::SampleEncounterStand()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterStand);
    if (!me->IsAlive() || !me->IsInCombat())
        return;
    uint32 const now = getMSTime();
    if (_encounterSampleMs && getMSTimeDiff(_encounterSampleMs, now) < 5000)
        return;
    BotEncounter::NoGo noGo;
    if (!BotEncounter::ActiveNoGo(me, noGo))
        return;
    _encounterSampleMs = now ? now : 1;
    Unit* const bossVictim = noGo.Boss->GetVictim();
    BotEvent("Combat", "encounter", "stand_sample").Bot(me).UInt("encounter", noGo.Rule->DungeonEncounterId)
        .Str("role", EncounterRole(me)).Real("no_go_yd", std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y))
        .Real("boss_no_go_yd", std::hypot(noGo.Boss->GetPositionX() - noGo.X, noGo.Boss->GetPositionY() - noGo.Y))
        .Real("boss_yd", me->GetExactDist2d(noGo.Boss)).Bool("boss_on_me", bossVictim == me)
        .Bool("boss_in_reach", me->IsWithinMeleeRange(noGo.Boss)).Real("boss_reach", me->GetMeleeRange(noGo.Boss))
        .Bool("on_boss", me->GetVictim() == noGo.Boss)
        .Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Emit();
}

bool BotAI::WalkOutSpotUsable(Player* bot, float x, float y)
{
    if (!bot || !bot->IsInWorld())
        return false;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(bot);
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE);
    if (EncounterSpotInHazard(bot, hazards, policy, x, y))
        return false;
    VictimHold const noHold;
    float z = 0.0f;
    return EscapeSpotUsable(bot, noHold, x, y, z);
}

void BotAI::AckPositionOrders()
{
    Group const* const group = me->GetGroup();
    if (!group)
        return;
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    if (!controller || !controller->PositionLane().Planned(group->GetGUID()))
        return;
    BotOrder::Board& board = controller->OrderBoard();
    std::vector<uint64> ids;
    for (BotOrder::Order const& order : board.All())
        if ((order.Kind == BotOrder::OrderKind::WalkOut || order.Kind == BotOrder::OrderKind::Stand
                || order.Kind == BotOrder::OrderKind::Spread || order.Kind == BotOrder::OrderKind::Stack) && order.Bot == me->GetGUID()
            && order.State == BotOrder::OrderState::Issued)
            ids.push_back(order.Id);
    if (ids.empty())
        return;
    bool const held = me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT);
    BotOrder::Reason const refusal = !me->IsAlive() ? BotOrder::Reason::Dead : held ? BotOrder::Reason::Stunned : BotOrder::Reason::None;
    uint32 const now = getMSTime();
    for (uint64 const id : ids)
        board.Ack(id, refusal, now);
    BotOrder::EmitChanges(board, me->GetMap());
}

Optional<BotOrder::Order> BotAI::StandOrder(BotOrder::PositionRole role)
{
    Group const* const group = me->GetGroup();
    if (!group)
        return {};
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    if (!controller)
        return {};
    BotPositionPlan::Lane lane = controller->PositionLane();
    if (!lane.Planned(group->GetGUID()))
        return {};
    BotOrder::Order const* const order = lane.StandOf(me->GetGUID());
    if (!order || order->Position.Role != role)
        return {};
    return *order;
}

void BotAI::FireStandOrder(uint64 id)
{
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    if (controller && controller->PositionLane().Fire(id, getMSTime()))
        BotOrder::EmitChanges(controller->OrderBoard(), me->GetMap());
}

Optional<bool> BotAI::ExecuteWalkOutOrder(BotEncounter::WalkOutRule const& rule, Unit* caster, bool landed)
{
    Group const* const group = me->GetGroup();
    if (!group || !caster)
        return {};
    Spell const* const spell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    if (!spell || spell->GetSpellInfo()->Id != rule.CastSpell || !BotPositionOrders::PlansWalkOut(rule.Yards, ThreatVictimOf(caster) == me))
        return {};
    Optional<BotOrder::Order> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return {};
        BotPositionPlan::Lane lane = controller->PositionLane();
        if (!lane.Planned(group->GetGUID()))
            return {};
        if (BotOrder::Order const* const order = lane.WalkOutOf(me->GetGUID(), caster->GetGUID(), spell->m_castId))
            mine = *order;
    }
    // The controller plans this walk-out: the bot picks no spot of its own for the cast.
    _encounterWalkOutOrdered = true;
    if (!mine || mine->State == BotOrder::OrderState::Refused || mine->State == BotOrder::OrderState::Cancelled
        || mine->State == BotOrder::OrderState::Expired)
        return false;

    // The executor's check, on every tick until the bot stands at the spot: held in place, or the spot out of the run's
    // reach in the time the order leaves.
    uint32 const now = getMSTime();
    float const spotYd = me->GetExactDist2d(mine->Position.X, mine->Position.Y);
    bool const arrived = spotYd <= 1.5f;
    BotOrder::Reason refusal = BotOrder::Reason::None;
    if (BotOrder::IsUnfired(mine->State) && !arrived)
    {
        float const runSeconds = float(std::max<int64>(BotOrder::Diff(mine->Position.DeadlineMs, now), 0)) / 1000.0f;
        if (!me->IsAlive())
            refusal = BotOrder::Reason::Dead;
        else if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT))
            refusal = BotOrder::Reason::Stunned;
        else if (spotYd > mine->Position.ToleranceYd + me->GetSpeed(MOVE_RUN) * runSeconds)
            refusal = BotOrder::Reason::Range;
    }
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return {};
        BotOrder::Board& board = controller->OrderBoard();
        if (mine->State == BotOrder::OrderState::Issued || refusal != BotOrder::Reason::None)
            board.Ack(mine->Id, refusal, now);
        if (refusal == BotOrder::Reason::None && arrived && BotOrder::IsUnfired(mine->State))
            controller->PositionLane().Fire(mine->Id, now);
        BotOrder::EmitChanges(board, me->GetMap());
    }
    if (refusal != BotOrder::Reason::None)
    {
        // The bot gives the spot up; the controller orders another one, or none.
        _encounterWalkOut = false;
        return false;
    }

    if (!_encounterWalkOut || _encounterWalkOutSpell != rule.CastSpell
        || std::hypot(_encounterWalkOutX - mine->Position.X, _encounterWalkOutY - mine->Position.Y) > 0.5f)
    {
        _encounterWalkOut = true;
        _encounterWalkOutSpell = rule.CastSpell;
        _encounterWalkOutX = mine->Position.X;
        _encounterWalkOutY = mine->Position.Y;
        _encounterWalkOutZ = EncounterSpotFloor(me, mine->Position.X, mine->Position.Y);
        _encounterWalkOutEdge = mine->Position.Edge;
        _encounterWalkOutLanded = landed;
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
        BotEvent("Combat", "encounter", "walk_out").Bot(me).UInt("encounter", policy ? policy->DungeonEncounterId : 0)
            .UInt("spell", rule.CastSpell).Str("result", mine->Position.Edge ? "order_edge" : "order").Str("caster", caster->GetName())
            .Bool("casting", true).Real("spot_boss_yd", caster->GetExactDist2d(_encounterWalkOutX, _encounterWalkOutY))
            .Bool("boss_on_me", ThreatVictimOf(caster) == me).Real("spot_x", _encounterWalkOutX).Real("spot_y", _encounterWalkOutY)
            .Real("travel_yd", spotYd).Real("nearest_member_yd", mine->Position.ClearYd).UInt("order_id", mine->Id)
            .UInt("attempt", mine->Attempt).Emit();
    }
    return true;
}

bool BotAI::UpdateEncounterWalkOut()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterWalkOut);
    auto release = [this](char const* why)
    {
        if (_encounterWalkOut)
        {
            float nearest = -1.0f;
            if (Group* const group = me->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player* const member = reference.GetSource(); member && member != me && member->IsAlive() && member->IsInMap(me))
                        if (float const yd = me->GetExactDist2d(member); nearest < 0.0f || yd < nearest)
                            nearest = yd;
            BotEvent("Combat", "encounter", "walk_out_end").Bot(me).UInt("spell", _encounterWalkOutSpell).Str("why", why)
                .Real("nearest_member_yd", nearest).Real("spot_yd", std::hypot(me->GetPositionX() - _encounterWalkOutX, me->GetPositionY() - _encounterWalkOutY))
                .Bool("landed", _encounterWalkOutLanded).Emit();
        }
        _encounterWalkOut = false;
        _encounterWalkOutSpell = 0;
        _encounterWalkOutLanded = false;
        _encounterWalkOutRefusedLogged = false;
        _encounterWalkOutHoldUntilMs = 0;
        _encounterWalkOutRepickMs = 0;
        _encounterWalkOutOrdered = false;
        return false;
    };

    // The fight can end (the boss dies) with echoes of an edge walk's cast still in flight: the bot keeps its spot until
    // they have landed.
    auto holdForEchoes = [this]()
    {
        int64 next = 0;
        int64 last = 0;
        if (!me->IsAlive() || !_encounterWalkOut || !_encounterWalkOutEdge || !BotHazard::PendingImpactWindow(me->GetGUID(), next, last))
            return false;
        if (me->GetExactDist2d(_encounterWalkOutX, _encounterWalkOutY) > 1.5f)
            EncounterMoveTo(_encounterWalkOutX, _encounterWalkOutY, _encounterWalkOutZ, "walk_out", /*hazards=*/false);
        else if (me->isMoving())
            me->StopMoving();
        return true;
    };

    if (!me->IsAlive() || !me->IsInCombat() || !me->GetGroup())
        return holdForEchoes() ? true : release("not_fighting");
    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || policy->WalkOuts.empty())
        return holdForEchoes() ? true : release("no_rule");

    BotEncounter::WalkOutRule const* rule = nullptr;
    Unit* caster = nullptr;
    bool casting = false;
    for (BotEncounter::WalkOutRule const& candidate : policy->WalkOuts)
    {
        std::list<Creature*> found;
        BotPerf::Timed(BotPerf::Id::EncounterCasterScan, [&] { me->GetCreatureListWithEntryInGrid(found, candidate.CasterEntry, EncounterSearchYards); });
        for (Creature* creature : found)
        {
            if (!creature->IsAlive())
                continue;
            Spell const* const spell = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            if (spell && spell->GetSpellInfo()->Id == candidate.CastSpell && spell->m_targets.GetUnitTarget() == me)
            {
                rule = &candidate;
                caster = creature;
                casting = true;
                break;
            }
        }
        // An aura whose area the controller places (a spread or stack order) is walked by that order
        // (`ExecuteCarriedOrder`, under the carried-area layer), not by this rule.
        if (!rule && me->HasAura(candidate.CastSpell) && !CarriedPlacedByController(candidate.CastSpell))
        {
            rule = &candidate;
            caster = boss;
        }
        if (rule)
            break;
    }
    // An edge walk keeps its spot until the cast's last echo has landed: the echoes are still in flight when the aura
    // ends, and they land at the target's position at landing time. The hold runs to the last echo announced for this
    // bot (`BotHazard::PendingImpactWindow`) plus a margin.
    constexpr uint32 EchoHoldMarginMs = 500;
    int64 impactNextMs = 0;
    int64 impactLastMs = 0;
    bool const impactsPending = _encounterWalkOut && _encounterWalkOutEdge
        && BotHazard::PendingImpactWindow(me->GetGUID(), impactNextMs, impactLastMs);
    uint32 const holdNow = getMSTime();
    if (impactsPending)
    {
        uint32 const until = holdNow + uint32(impactLastMs) + EchoHoldMarginMs;
        if (!_encounterWalkOutHoldUntilMs || int32(until - _encounterWalkOutHoldUntilMs) > 0)
            _encounterWalkOutHoldUntilMs = until ? until : 1;
    }
    bool holding = false;
    if (!rule && _encounterWalkOut && _encounterWalkOutEdge && _encounterWalkOutHoldUntilMs
        && int32(_encounterWalkOutHoldUntilMs - holdNow) > 0)
    {
        for (BotEncounter::WalkOutRule const& candidate : policy->WalkOuts)
            if (candidate.CastSpell == _encounterWalkOutSpell)
                rule = &candidate;
        if (rule)
        {
            holding = true;
            caster = boss;
        }
    }
    if (!rule)
        return release(_encounterWalkOutHoldUntilMs ? "echoes_landed" : "resolved");

    bool const landed = me->HasAura(rule->CastSpell);
    // The other members' centre, and the nearest of them.
    auto nearestMember = [this](float x, float y)
    {
        float nearest = -1.0f;
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member != me && member->IsAlive() && member->IsInMap(me))
                    if (float const yd = member->GetExactDist2d(x, y); nearest < 0.0f || yd < nearest)
                        nearest = yd;
        return nearest;
    };
    if (landed && !_encounterWalkOutLanded && _encounterWalkOut)
    {
        _encounterWalkOutLanded = true;
        BotEvent("Combat", "encounter", "walk_out_landed").Bot(me).UInt("spell", rule->CastSpell)
            .Real("nearest_member_yd", nearestMember(me->GetPositionX(), me->GetPositionY()))
            .Real("boss_yd", caster ? me->GetExactDist2d(caster) : -1.0f)
            .Real("spot_yd", std::hypot(me->GetPositionX() - _encounterWalkOutX, me->GetPositionY() - _encounterWalkOutY)).Emit();
    }

    // On an instance whose controller plans the walk-out, the spot is its order's.
    if (casting && caster && !holding)
        if (Optional<bool> const ordered = ExecuteWalkOutOrder(*rule, caster, landed); ordered && !*ordered)
            return false;

    // The target that holds the casting boss walks out for the cast, and the other tank taunts the boss when the cast
    // lands (UpdateEncounterTankSwap), so the boss stays at its stand. Without another tank whose taunt is ready by then,
    // it steps only a few yards out on the side away from the disk: the boss, which follows it when the cast ends, stays
    // near its stand.
    // A rule of 30 yd or more is a cast whose damage falls with the distance from the caster (Possession Barrage): its
    // target walks out in full even when the boss follows it.
    constexpr float FullWalkOutYards = 30.0f;
    bool shortStep = false;
    if (casting && !_encounterWalkOut && caster && ThreatVictimOf(caster) == me && rule->Yards < FullWalkOutYards)
        if (Spell const* const spell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            shortStep = !OtherTankCanTaunt(caster->ToCreature(), uint32(std::max(spell->GetTimer(), 0)));

    BotEncounter::NoGo noGo;
    bool const hasNoGo = BotEncounter::ActiveNoGo(me, noGo);
    if (shortStep && hasNoGo)
    {
        constexpr float ShortStepYards = 6.0f;
        float const out = std::atan2(caster->GetPositionY() - noGo.Y, caster->GetPositionX() - noGo.X);
        float const x = me->GetPositionX() + std::cos(out) * ShortStepYards;
        float const y = me->GetPositionY() + std::sin(out) * ShortStepYards;
        float z = 0.0f;
        VictimHold const noHold;
        bool const usable = EscapeSpotUsable(me, noHold, x, y, z);
        if (usable)
        {
            _encounterWalkOutX = x;
            _encounterWalkOutY = y;
            _encounterWalkOutZ = z;
        }
        else
        {
            _encounterWalkOutX = me->GetPositionX();
            _encounterWalkOutY = me->GetPositionY();
            _encounterWalkOutZ = me->GetPositionZ();
        }
        _encounterWalkOut = true;
        _encounterWalkOutSpell = rule->CastSpell;
        _encounterWalkOutLanded = landed;
        BotEvent("Combat", "encounter", "walk_out").Bot(me).UInt("encounter", policy->DungeonEncounterId).UInt("spell", rule->CastSpell)
            .Str("result", usable ? "short_step" : "short_step_in_place").Str("caster", caster->GetName()).Bool("casting", casting)
            .Bool("boss_on_me", true).Real("spot_x", _encounterWalkOutX).Real("spot_y", _encounterWalkOutY)
            .Real("travel_yd", std::hypot(_encounterWalkOutX - me->GetPositionX(), _encounterWalkOutY - me->GetPositionY()))
            .Real("spot_no_go_yd", std::hypot(_encounterWalkOutX - noGo.X, _encounterWalkOutY - noGo.Y))
            .Real("nearest_member_yd", nearestMember(_encounterWalkOutX, _encounterWalkOutY)).Emit();
    }
    // An edge spot another member has come within KeepClearYards of, while echoes are in flight, is picked again.
    constexpr float KeepClearYards = 12.0f;
    constexpr uint32 RepickGapMs = 500;
    bool repick = false;
    float repickBaseYd = -1.0f;
    if (_encounterWalkOut && _encounterWalkOutEdge && _encounterWalkOutSpell == rule->CastSpell && (holding || landed) && impactsPending
        && getMSTimeDiff(_encounterWalkOutRepickMs, holdNow) >= RepickGapMs)
    {
        float const spotClear = nearestMember(_encounterWalkOutX, _encounterWalkOutY);
        if (spotClear >= 0.0f && spotClear < KeepClearYards)
        {
            repick = true;
            repickBaseYd = spotClear;
            _encounterWalkOutRepickMs = holdNow ? holdNow : 1;
        }
    }
    // A walk-out the controller ordered keeps the order's spot; only the re-pick while echoes are in flight is the bot's.
    if (_encounterWalkOutOrdered && !_encounterWalkOut)
        return false;
    if ((!_encounterWalkOutOrdered && (!_encounterWalkOut || _encounterWalkOutSpell != rule->CastSpell)) || repick)
    {
        float sumX = 0.0f;
        float sumY = 0.0f;
        uint32 members = 0;
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member != me && member->IsAlive() && member->IsInMap(me)
                    && me->GetExactDist2d(member) < 80.0f)
                {
                    sumX += member->GetPositionX();
                    sumY += member->GetPositionY();
                    ++members;
                }
        if (!members)
            return release("alone");
        float const centreX = sumX / float(members);
        float const centreY = sumY / float(members);
        float away = std::atan2(me->GetPositionY() - centreY, me->GetPositionX() - centreX);
        if (me->GetExactDist2d(centreX, centreY) < 2.0f)
            away = policy->Stand.Bearing;
        std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
        VictimHold const noHold;
        // The candidates: rings round the bot and round the members' centre. A spot the rule's yards from every member
        // wins, then the shortest walk (a walk round the no-go disk counts its detour); a walk longer than the cast leaves
        // time for is no candidate.
        struct Candidate
        {
            float X;
            float Y;
            float Score;
            float Clear;
            float Travel;
        };
        std::vector<Candidate> candidates;
        uint32 tried = 0;
        float const speed = me->GetSpeed(MOVE_RUN);
        float maxTravel = std::max(15.0f, speed * 5.0f);
        // A cast whose damage falls with the distance (rule of 30 yd or more) in an encounter with an arena: its target
        // runs to the arena's edge on the far side from the raid, as far as the rest of the cast lets it.
        bool const edgeWalk = rule->Yards >= FullWalkOutYards && policy->Arena.Radius > 0.0f;
        constexpr float EdgeMarginYards = 5.0f;
        if (edgeWalk && casting && caster)
            if (Spell const* const spell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                maxTravel = std::max(maxTravel, speed * (float(std::max(spell->GetTimer(), 0)) / 1000.0f + 1.0f));
        // A re-pick walks only as far as the time before the next echo lands allows.
        if (repick)
            maxTravel = speed * (float(std::max<int64>(impactNextMs, 0)) / 1000.0f);
        bool edgeCandidate = false;
        auto consider = [&](float x, float y)
        {
            ++tried;
            if (hasNoGo && BotEncounter::InsideNoGo(noGo, x, y, me->GetCombatReach() + 1.0f))
                return;
            // With a stand, the spot is on the stand's side of the disk: the boss that follows its tank out and back
            // never crosses the disk.
            if (hasNoGo && policy->Stand.BossYd > 0.0f
                && (x - noGo.X) * std::cos(policy->Stand.Bearing) + (y - noGo.Y) * std::sin(policy->Stand.Bearing) < noGo.Radius)
                return;
            if (EncounterSpotInHazard(me, hazards, policy, x, y))
                return;
            float travel = me->GetExactDist2d(x, y);
            float wx = 0.0f;
            float wy = 0.0f;
            if (hasNoGo && BotEncounter::NoGoDetour(noGo, me->GetCombatReach() + 1.0f, me->GetPositionX(), me->GetPositionY(), x, y, wx, wy))
                travel = me->GetExactDist2d(wx, wy) + std::hypot(x - wx, y - wy) + noGo.Radius;
            if (travel > maxTravel)
                return;
            if (edgeCandidate)
            {
                // An edge spot farther from every member wins; the walk breaks a tie. Every edge spot ranks before the
                // rings round the bot, which stay as the fallback.
                float const clear = nearestMember(x, y);
                if (repick && clear <= repickBaseYd + 1.0f)
                    return;
                candidates.push_back({ x, y, -1000.0f - clear + 0.1f * travel, clear, travel });
                return;
            }
            if (repick)
                return;
            float const clear = std::min(nearestMember(x, y), rule->Yards);
            candidates.push_back({ x, y, travel + 3.0f * (rule->Yards - clear), clear, travel });
        };
        if (edgeWalk)
        {
            edgeCandidate = true;
            float const edge = policy->Arena.Radius - EdgeMarginYards;
            for (uint32 i = 0; i < 72; ++i)
            {
                float const angle = float(2.0 * M_PI) * float(i) / 72.0f;
                consider(policy->Arena.X + std::cos(angle) * edge, policy->Arena.Y + std::sin(angle) * edge);
            }
            edgeCandidate = false;
        }
        for (float const distance : { rule->Yards * 0.6f, rule->Yards, rule->Yards * 1.3f })
            for (uint32 i = 0; i < 24; ++i)
            {
                float const angle = away + float(2.0 * M_PI) * float(i) / 24.0f;
                consider(me->GetPositionX() + std::cos(angle) * distance, me->GetPositionY() + std::sin(angle) * distance);
                consider(centreX + std::cos(angle) * (distance + 2.0f), centreY + std::sin(angle) * (distance + 2.0f));
            }
        std::sort(candidates.begin(), candidates.end(), [](Candidate const& a, Candidate const& b) { return a.Score < b.Score; });
        bool found = false;
        uint32 queries = 0;
        for (Candidate const& candidate : candidates)
        {
            if (queries++ >= 8)
                break;
            float z = 0.0f;
            if (!EscapeSpotUsable(me, noHold, candidate.X, candidate.Y, z))
                continue;
            _encounterWalkOutX = candidate.X;
            _encounterWalkOutY = candidate.Y;
            _encounterWalkOutZ = z;
            _encounterWalkOutEdge = candidate.Score < -500.0f;
            found = true;
            break;
        }
        if (!found && repick)
        {
            // No edge spot is clearer and reachable in time: the bot keeps the spot it has.
        }
        else if (!found)
        {
            if (!_encounterWalkOutRefusedLogged)
            {
                _encounterWalkOutRefusedLogged = true;
                BotEvent("Combat", "encounter", "walk_out").Bot(me).UInt("spell", rule->CastSpell).Str("result", "no_spot").UInt("tried", tried)
                    .Real("centre_yd", me->GetExactDist2d(centreX, centreY)).Emit();
            }
            return false;
        }
        if (found)
        {
        _encounterWalkOut = true;
        _encounterWalkOutSpell = rule->CastSpell;
        if (!repick)
            _encounterWalkOutLanded = landed;
        BotEvent("Combat", "encounter", "walk_out").Bot(me).UInt("encounter", policy->DungeonEncounterId).UInt("spell", rule->CastSpell)
            .Str("result", repick ? "edge_repick" : edgeWalk && _encounterWalkOutEdge ? "edge" : "spot").Str("caster", caster ? caster->GetName() : std::string()).Bool("casting", casting)
            .Real("spot_boss_yd", caster ? caster->GetExactDist2d(_encounterWalkOutX, _encounterWalkOutY) : -1.0f)
            .Bool("boss_on_me", caster && ThreatVictimOf(caster) == me)
            .Real("spot_x", _encounterWalkOutX).Real("spot_y", _encounterWalkOutY)
            .Real("travel_yd", std::hypot(_encounterWalkOutX - me->GetPositionX(), _encounterWalkOutY - me->GetPositionY()))
            .Real("centre_yd", std::hypot(_encounterWalkOutX - centreX, _encounterWalkOutY - centreY))
            .Real("nearest_member_yd", nearestMember(_encounterWalkOutX, _encounterWalkOutY))
            .Real("nearest_member_now_yd", nearestMember(me->GetPositionX(), me->GetPositionY())).UInt("tried", tried)
            .Bool("holding", holding).Real("was_clear_yd", repickBaseYd).Emit();
        }
    }

    float const z = _encounterWalkOutZ;
    if (me->GetExactDist2d(_encounterWalkOutX, _encounterWalkOutY) > 1.5f)
        // The spot itself is clear of the fight's ground hazards; the walk to it goes round the no-go disk only, as a
        // detour round each moving hazard turns the walk back and forth until the cast ends.
        EncounterMoveTo(_encounterWalkOutX, _encounterWalkOutY, z, "walk_out", /*hazards=*/false);
    else
    {
        if (me->isMoving())
            me->StopMoving();
        if (caster)
            FaceForAction(me, caster);
    }
    return true;
}

bool BotAI::UpdateEncounterTankStand(Unit* target)
{
    if (!target || !sBotLfgMgr->IsPartyTank(me))
        return false;
    BotEncounter::NoGo noGo;
    if (!BotEncounter::ActiveNoGo(me, noGo) || noGo.Rule->Stand.BossYd <= 0.0f)
        return false;
    Creature* const boss = target->ToCreature();
    // An add near the disk: the tank takes it from a spot outside the disk, as a melee member does.
    if (!boss || std::find(noGo.Rule->BossEntries.begin(), noGo.Rule->BossEntries.end(), boss->GetEntry()) == noGo.Rule->BossEntries.end())
        return UpdateEncounterMeleeRim(target);

    Unit* const victim = boss->GetVictim();
    if (victim != me)
    {
        // The boss is on the other tank: this one stands with the melee.
        Player* const holder = victim ? victim->ToPlayer() : nullptr;
        if (holder && IsPartyMate(holder) && sBotLfgMgr->IsPartyTank(holder))
            return UpdateEncounterMeleeRim(target);
        // The boss outside the disk on nobody's tank (walking back to its home, or on a member): the tank fights it from
        // a spot outside the disk, never following it in.
        // The boss inside the disk on nobody's tank (the pull, or a member it turned on): the tank takes it from its
        // stand with a taunt instead of walking in.
        if (!BotEncounter::InsideNoGo(noGo, boss->GetPositionX(), boss->GetPositionY(), 0.0f))
            return UpdateEncounterMeleeRim(target);
        uint32 const tauntNow = getMSTime();
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(me, BotRotationDsl::DerivedSpell::Taunt);
        SpellInfo const* const tauntInfo = taunt ? sSpellMgr->GetSpellInfo(taunt, me->GetMap()->GetDifficultyID()) : nullptr;
        if (tauntInfo && me->GetSpellHistory()->IsReady(tauntInfo) && me->IsWithinDistInMap(boss, 30.0f) && me->IsWithinLOSInMap(boss)
            && (!_encounterSwapMs || getMSTimeDiff(_encounterSwapMs, tauntNow) >= 1500))
        {
            _encounterSwapMs = tauntNow ? tauntNow : 1;
            if (me->IsNonMeleeSpellCast(false))
                me->InterruptNonMeleeSpells(false);
            FaceForAction(me, boss);
            SpellCastResult const result = me->CastSpell(boss, taunt, CastSpellExtraArgs());
            BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank_taunt").UInt("encounter", noGo.Rule->DungeonEncounterId)
                .Str("victim", victim ? victim->GetName() : std::string("none")).UInt("taunt", taunt)
                .Str("result", result == SPELL_CAST_OK ? "taunted" : "failed").UInt("cast_result", uint32(result)).Emit();
        }
    }

    // The stand works only on a boss that walks to its tank. One that is not on this tank (no victim during a channelled
    // phase at her home, or a member until the taunt lands), or one rooted or casting out of the tank's reach, stays
    // where it is: the tank fights it from the melee spot beside it instead of waiting at the stand out of reach.
    if (boss->GetVictim() != me || (boss->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_CASTING) && !me->IsWithinMeleeRange(boss)))
    {
        uint32 const heldNow = getMSTime();
        if (!_encounterTankHeldLogMs || getMSTimeDiff(_encounterTankHeldLogMs, heldNow) >= 5000)
        {
            _encounterTankHeldLogMs = heldNow ? heldNow : 1;
            BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank_held_boss").UInt("encounter", noGo.Rule->DungeonEncounterId)
                .Str("victim", boss->GetVictim() ? boss->GetVictim()->GetName() : std::string("none"))
                .Bool("rooted", boss->HasUnitState(UNIT_STATE_ROOT)).Bool("casting", boss->HasUnitState(UNIT_STATE_CASTING))
                .Real("boss_no_go_yd", std::hypot(boss->GetPositionX() - noGo.X, boss->GetPositionY() - noGo.Y))
                .Bool("in_reach", me->IsWithinMeleeRange(boss)).Emit();
        }
        return UpdateEncounterMeleeRim(target);
    }

    // The boss is on this tank: the tank stands BossYd plus its melee reach from the centre on the stand's bearing, so the
    // boss, which comes to melee reach of it, stops about BossYd from the centre.
    float const reach = me->GetMeleeRange(boss);
    float standYd = noGo.Rule->Stand.BossYd + std::max(reach - 1.0f, 2.0f);
    float bearing = noGo.Rule->Stand.Bearing;
    // On an instance whose controller plans the stand, the place is the tank's stand order's.
    Optional<BotOrder::Order> const order = StandOrder(BotOrder::PositionRole::Tank);
    bool const ordered = order && order->Target == boss->GetGUID();
    if (ordered)
    {
        standYd = order->Position.RadiusYd;
        bearing = order->Position.Bearing;
    }
    // A boss left farther out than its stand (it followed a member out) comes back in only when its tank stands nearer
    // the centre by as much: it walks no closer than melee reach of the tank.
    float const bossOut = std::hypot(boss->GetPositionX() - noGo.X, boss->GetPositionY() - noGo.Y) - noGo.Rule->Stand.BossYd;
    if (victim == me && bossOut > 3.0f)
        standYd = std::max(standYd - bossOut, noGo.Radius + me->GetCombatReach() + 1.5f);
    float const x = noGo.X + std::cos(bearing) * standYd;
    float const y = noGo.Y + std::sin(bearing) * standYd;
    float const z = EncounterSpotFloor(me, x, y);

    uint32 const now = getMSTime();
    float const away = me->GetExactDist2d(x, y);
    if (ordered && order->State == BotOrder::OrderState::Accepted && away <= 1.5f)
        FireStandOrder(order->Id);
    if (_encounterStandKind != 1 || getMSTimeDiff(_encounterStandLogMs, now) >= 5000)
    {
        _encounterStandKind = 1;
        _encounterStandLogMs = now;
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank").UInt("encounter", noGo.Rule->DungeonEncounterId)
            .Real("spot_x", x).Real("spot_y", y).Real("spot_yd", away).Real("reach", reach)
            .Real("no_go_yd", std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y))
            .Real("boss_no_go_yd", std::hypot(boss->GetPositionX() - noGo.X, boss->GetPositionY() - noGo.Y))
            .Bool("in_reach", me->IsWithinMeleeRange(boss)).Emit();
    }
    MotionMaster* const motion = me->GetMotionMaster();
    if (away > 1.5f)
    {
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        EncounterMoveTo(x, y, z, "tank_stand");
        return true;
    }
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    FaceForAction(me, boss);
    return true;
}

bool BotAI::BossHoldsItsGround(Creature* boss)
{
    return HoldsItsGround(boss);
}

void BotAI::AckTankOrders()
{
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    if (!controller)
        return;
    std::vector<uint64> ids;
    for (BotOrder::Order const& order : std::as_const(controller->OrderBoard()).Of(BotOrder::OrderKind::Tank))
        if (order.Bot == me->GetGUID() && order.State == BotOrder::OrderState::Issued && order.Tank.Role != BotOrder::TankRole::Taunt)
            ids.push_back(order.Id);
    for (uint64 const id : ids)
        BotTankOrders::Ack(*controller, id, me->IsAlive() ? BotOrder::Reason::None : BotOrder::Reason::Dead, me->GetMap());
}

bool BotAI::TankSoakHeld() const
{
    if (!sBotLfgMgr->IsPartyTank(me))
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    return controller && BotTankOrders::InSoakSet(*controller, me->GetGUID());
}

bool BotAI::RunTankTaunt(BotEncounter::Policy const& policy)
{
    std::optional<BotOrder::Order> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return false;
        mine = BotTankOrders::OpenOf(*controller, me->GetGUID(), BotOrder::TankRole::Taunt);
    }
    if (!mine)
    {
        _encounterTauntClose = false;
        return false;
    }
    auto answer = [this, &mine](BotOrder::Reason why)
    {
        if (BotControllerRef const controller = BotControllerRef::OfObject(me))
            BotTankOrders::Ack(*controller, mine->Id, why, me->GetMap());
    };
    Creature* const boss = ObjectAccessor::GetCreature(*me, mine->Target);
    if (!boss || !boss->IsAlive())
        return false;
    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(me, BotRotationDsl::DerivedSpell::Taunt);
    SpellInfo const* const tauntInfo = taunt ? sSpellMgr->GetSpellInfo(taunt, me->GetMap()->GetDifficultyID()) : nullptr;
    if (!tauntInfo)
    {
        answer(BotOrder::Reason::NotKnown);
        return false;
    }
    // A taunt on charges (Torment) is ready only with a charge left: HasCooldown does not see a spent charge.
    if (mine->State == BotOrder::OrderState::Issued)
    {
        if (!me->GetSpellHistory()->IsReady(tauntInfo))
        {
            answer(BotOrder::Reason::Cooldown);
            return false;
        }
        answer(BotOrder::Reason::None);
    }
    // A boss that holds its ground swings its ranged attack at a victim out of its melee reach and never walks to it: the
    // tank walks into the boss's melee reach less the order's close first and taunts from there.
    if (mine->Tank.CloseYd > 0.0f && HoldsItsGround(boss) && !me->IsWithinMeleeRange(boss))
    {
        float const angle = boss->GetAbsoluteAngle(me);
        float const standYd = std::max(me->GetMeleeRange(boss) - mine->Tank.CloseYd, 0.0f);
        float const x = boss->GetPositionX() + std::cos(angle) * standYd;
        float const y = boss->GetPositionY() + std::sin(angle) * standYd;
        if (!_encounterTauntClose)
            BotEvent("Combat", "encounter", "taunt_close").Bot(me).UInt("encounter", policy.DungeonEncounterId)
                .Str("boss", boss->GetName()).Str("from", mine->Tank.FromName).Str("why", mine->Tank.Why).UInt("order_id", mine->Id)
                .Real("boss_yd", me->GetExactDist2d(boss)).Real("reach_yd", me->GetMeleeRange(boss)).Emit();
        _encounterTauntClose = true;
        _tankSwapWalked = true;
        EncounterMoveTo(x, y, EncounterSpotFloor(me, x, y), "taunt_close");
        return true;
    }
    _encounterTauntClose = false;
    if (!me->GetSpellHistory()->IsReady(tauntInfo))
        return false;
    if (!me->IsWithinDistInMap(boss, TauntRangeYards) || !me->IsWithinLOSInMap(boss))
    {
        float const angle = boss->GetAbsoluteAngle(me);
        float const x = boss->GetPositionX() + std::cos(angle) * (TauntReturnYards - 5.0f);
        float const y = boss->GetPositionY() + std::sin(angle) * (TauntReturnYards - 5.0f);
        _tankSwapWalked = true;
        EncounterMoveTo(x, y, boss->GetPositionZ(), "taunt_return");
        return true;
    }
    uint32 const now = getMSTime();
    if (_encounterSwapMs && getMSTimeDiff(_encounterSwapMs, now) < 1500)
        return false;
    _encounterSwapMs = now ? now : 1;
    if (me->IsNonMeleeSpellCast(false))
        me->InterruptNonMeleeSpells(false);
    FaceForAction(me, boss);
    SpellCastResult const result = me->CastSpell(boss, taunt, CastSpellExtraArgs());
    BotEvent("Combat", "encounter", "tank_swap").Bot(me).UInt("encounter", policy.DungeonEncounterId)
        .Str("boss", boss->GetName()).Str("from", mine->Tank.FromName).Str("why", mine->Tank.Why).UInt("aura", policy.TankSwap.Aura)
        .UInt("from_stacks", mine->Tank.FromStacks).UInt("own_stacks", policy.TankSwap.Aura ? me->GetAuraCount(policy.TankSwap.Aura) : 0)
        .UInt("taunt", taunt).UInt("order_id", mine->Id)
        .Str("result", result == SPELL_CAST_OK ? "taunted" : "failed").UInt("cast_result", uint32(result)).Emit();
    if (result != SPELL_CAST_OK)
        return false;
    if (BotControllerRef const controller = BotControllerRef::OfObject(me))
        BotTankOrders::Fire(*controller, mine->Id, me->GetMap());
    if (_assistTarget != boss->GetGUID())
    {
        _assistTarget = boss->GetGUID();
        _assistTargetSinceMs = now;
    }
    return true;
}

bool BotAI::UpdateTankSoakOrder(Unit* target)
{
    if (!sBotLfgMgr->IsPartyTank(me))
        return false;
    std::optional<BotOrder::Order> mine;
    bool inSet = false;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return false;
        mine = BotTankOrders::OpenOf(*controller, me->GetGUID(), BotOrder::TankRole::Soak);
        inSet = BotTankOrders::InSoakSet(*controller, me->GetGUID());
        if (mine && mine->State == BotOrder::OrderState::Issued)
            BotTankOrders::Ack(*controller, mine->Id, BotOrder::Reason::None, me->GetMap());
    }
    if (!mine && !inSet)
    {
        _tankSoakLogged = 0;
        return false;
    }
    // Between two impacts, out of the melee reach of a boss that holds its ground: the boss's swing at a victim out of
    // its reach is its ranged attack, so the tank steps back in; the next impact's order walks it out again.
    if (!mine)
        if (Creature* const boss = target ? target->ToCreature() : nullptr; boss && HoldsItsGround(boss) && !me->IsWithinMeleeRange(boss))
            return false;
    _cleaveSpot.Has = false;
    _meleeChaseGenerator = nullptr;
    MotionMaster* const motion = me->GetMotionMaster();
    if (mine)
    {
        float const away = me->GetExactDist2d(mine->Tank.X, mine->Tank.Y);
        if (_tankSoakLogged != mine->Id)
        {
            _tankSoakLogged = mine->Id;
            BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank_soak").UInt("order_id", mine->Id).UInt("spell", mine->Spell)
                .Real("slam_x", mine->Tank.X).Real("slam_y", mine->Tank.Y).Real("radius", mine->Tank.Radius).Real("slam_yd", away)
                .Real("lands_in_ms", float(BotOrder::Diff(mine->Tank.LandMs, getMSTime())))
                .Str("target", target ? target->GetName() : std::string("none")).Emit();
        }
        if (away > mine->Tank.Radius * mine->Tank.Share)
        {
            EncounterMoveTo(mine->Tank.X, mine->Tank.Y, EncounterSpotFloor(me, mine->Tank.X, mine->Tank.Y), "tank_soak", /*hazards=*/false);
            return true;
        }
        if (mine->State != BotOrder::OrderState::Fired)
            if (BotControllerRef const controller = BotControllerRef::OfObject(me))
                BotTankOrders::Fire(*controller, mine->Id, me->GetMap());
    }
    // In the impact, or between two impacts of the set: the tank stays where it stands.
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    if (target)
        FaceForAction(me, target);
    return true;
}

bool BotAI::UpdateTankHomeOrder()
{
    std::optional<BotOrder::Order> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return false;
        mine = BotTankOrders::OpenOf(*controller, me->GetGUID(), BotOrder::TankRole::Home);
    }
    if (!mine)
        return false;
    Creature* const boss = ObjectAccessor::GetCreature(*me, mine->Target);
    if (!boss || !boss->IsAlive())
        return false;
    float const away = me->GetExactDist2d(mine->Tank.X, mine->Tank.Y);
    uint32 const now = getMSTime();
    if (!_encounterStillHomeLogMs || getMSTimeDiff(_encounterStillHomeLogMs, now) >= 5000)
    {
        _encounterStillHomeLogMs = now ? now : 1;
        Position const& home = boss->GetHomePosition();
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "still_boss_home").UInt("order_id", mine->Id).Str("boss", boss->GetName())
            .Real("boss_home_yd", boss->GetExactDist2d(home.GetPositionX(), home.GetPositionY())).Real("spot_x", mine->Tank.X)
            .Real("spot_y", mine->Tank.Y).Real("spot_yd", away).Real("reach", me->GetMeleeRange(boss)).Emit();
    }
    _cleaveSpot.Has = false;
    MotionMaster* const motion = me->GetMotionMaster();
    if (away > 1.5f)
    {
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        EncounterMoveTo(mine->Tank.X, mine->Tank.Y, EncounterSpotFloor(me, mine->Tank.X, mine->Tank.Y), "still_boss_home");
        return true;
    }
    if (mine->State == BotOrder::OrderState::Accepted)
        if (BotControllerRef const controller = BotControllerRef::OfObject(me))
            BotTankOrders::Fire(*controller, mine->Id, me->GetMap());
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    FaceForAction(me, boss);
    return true;
}

namespace
{
    /// The tests a pair stand spot passes for one bot and two bosses: both bosses in the bot's melee reach from its floor
    /// (the height between the floor and each boss counts), no ground hazard, no front shape and no harmful liquid.
    struct PairSpotTest
    {
        // The spot stands this share of the bot's melee range from each boss: a boss's step keeps it in reach.
        static constexpr float ReachShare = 0.8f;

        Player* Bot;
        Creature* A;
        Creature* B;
        float ReachA;
        float ReachB;
        BotEncounter::Policy const* Policy;
        std::vector<BotHazard::Hazard> Hazards;

        PairSpotTest(Player* bot, Creature* a, Creature* b) : Bot(bot), A(a), B(b),
            ReachA(bot->GetMeleeRange(a) * ReachShare), ReachB(bot->GetMeleeRange(b) * ReachShare),
            Policy(BotEncounter::ActivePolicy(bot)), Hazards(BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE)) { }

        bool ReachesBoth(float px, float py) const
        {
            float const z = Bot->GetPositionZ();
            return std::hypot(std::hypot(px - A->GetPositionX(), py - A->GetPositionY()), z - A->GetPositionZ()) <= ReachA
                && std::hypot(std::hypot(px - B->GetPositionX(), py - B->GetPositionY()), z - B->GetPositionZ()) <= ReachB;
        }

        // A front arc or line (a boss's frontal cast) covering the spot, as the hazard escape measures it: the arc's
        // radius and the line's half width grow by the bot's reach. `EncounterSpotInHazard` leaves these to the escape.
        bool InFront(float px, float py) const
        {
            constexpr float FrontMarginYd = 2.0f;
            for (BotHazard::Hazard const& hazard : Hazards)
            {
                if (!hazard.Source || !hazard.Frontal)
                    continue;
                float cx = 0.0f;
                float cy = 0.0f;
                BotHazard::GetCentre(hazard, cx, cy);
                float const dx = px - cx;
                float const dy = py - cy;
                float const radius = hazard.Radius + Bot->GetCombatReach() + FrontMarginYd;
                if (hazard.HalfWidth > 0.0f)
                {
                    float const along = dx * std::cos(hazard.Facing) + dy * std::sin(hazard.Facing);
                    float const across = -dx * std::sin(hazard.Facing) + dy * std::cos(hazard.Facing);
                    if (along >= -FrontMarginYd && along <= radius && std::fabs(across) <= hazard.HalfWidth + Bot->GetCombatReach() + FrontMarginYd)
                        return true;
                    continue;
                }
                if (std::hypot(dx, dy) > radius)
                    continue;
                if (std::fabs(Position::NormalizeOrientation(std::atan2(dy, dx) - hazard.Facing + float(M_PI)) - float(M_PI))
                    <= hazard.HalfAngle + 0.15f)
                    return true;
            }
            return false;
        }

        // A spot in a harmful liquid: the liquid step-out walks the bot off it as soon as it arrives.
        bool InLiquid(float px, float py, float pz) const
        {
            BotHazard::LiquidContact const contact = BotHazard::GetLiquidContact(Bot, px, py, pz);
            return contact.Contact && contact.Harmful && !Bot->IsImmuneToEnvironmentalDamage();
        }

        bool InHazard(float px, float py) const
        {
            return EncounterSpotInHazard(Bot, Hazards, Policy, px, py);
        }

        bool Usable(float px, float py, float pz) const
        {
            return ReachesBoth(px, py) && !InHazard(px, py) && !InFront(px, py) && !InLiquid(px, py, pz);
        }
    };
}

bool BotAI::PairSpotUsable(Player* bot, Creature* a, Creature* b, float x, float y, float z)
{
    if (!bot || !a || !b)
        return false;
    return PairSpotTest(bot, a, b).Usable(x, y, z);
}

bool BotAI::ChoosePairSpot(Player* bot, Creature* a, Creature* b, float lateral, float& x, float& y, float& z)
{
    if (!bot || !a || !b)
        return false;
    constexpr float SearchYd = 20.0f;
    constexpr float FloorStepYd = 2.0f;
    // The pair's angle from a spot CleaveFacing can face between (its cone less the margins).
    constexpr float ConeDeg = 108.0f;
    PairSpotTest const test(bot, a, b);
    // The spots on the line through the two bosses' midpoint square to the line between them, `lateral` along it: the
    // one nearest the bot that reaches both, on the bosses' floor and out of every ground hazard.
    float const mx = (a->GetPositionX() + b->GetPositionX()) * 0.5f;
    float const my = (a->GetPositionY() + b->GetPositionY()) * 0.5f;
    float const span = std::max(a->GetExactDist2d(b), 0.1f);
    float const ux = (b->GetPositionX() - a->GetPositionX()) / span;
    float const uy = (b->GetPositionY() - a->GetPositionY()) / span;
    float const nx = -uy;
    float const ny = ux;
    bool found = false;
    bool bestNarrow = false;
    float bestYd = 0.0f;
    for (float along = -SearchYd; along <= SearchYd; along += 1.0f)
    {
        float const px = mx + ux * lateral + nx * along;
        float const py = my + uy * lateral + ny * along;
        // The spot stands on the bosses' floor, or on the bot's own when the boss stands below it (a boss in a pool
        // under a platform's edge).
        if (!test.ReachesBoth(px, py) || test.InHazard(px, py) || test.InFront(px, py)
            || (SpotOffTargetFloor(bot, a, px, py, FloorStepYd) && SpotOffTargetFloor(bot, bot, px, py, FloorStepYd))
            || test.InLiquid(px, py, EncounterSpotFloor(bot, px, py)))
            continue;
        // A spot that sees the pair inside a frontal cleave's cone (CleaveFacing) is preferred over a nearer one that
        // does not.
        float const pairDeg = AngleOffDeg(std::atan2(a->GetPositionY() - py, a->GetPositionX() - px),
            std::atan2(b->GetPositionY() - py, b->GetPositionX() - px));
        bool const narrow = pairDeg <= ConeDeg;
        float const yd = bot->GetExactDist2d(px, py);
        if (!found || (narrow && !bestNarrow) || (narrow == bestNarrow && yd < bestYd))
        {
            found = true;
            bestNarrow = narrow;
            bestYd = yd;
            x = px;
            y = py;
        }
    }
    if (found)
        z = EncounterSpotFloor(bot, x, y);
    return found;
}

bool BotAI::UpdateEncounterPairStand(Unit* target)
{
    Creature* const creature = target ? target->ToCreature() : nullptr;
    Optional<BotOrder::Order> const order = creature && creature->IsAlive() && !creature->isMoving()
        ? StandOrder(BotOrder::PositionRole::Pair) : Optional<BotOrder::Order>();
    if (!order || (order->Target != creature->GetGUID() && order->Position.Other != creature->GetGUID()))
    {
        _cleaveSpot.Has = false;
        return false;
    }
    Creature* const other = ObjectAccessor::GetCreature(*me, order->Target == creature->GetGUID() ? order->Position.Other : order->Target);
    if (!other || !other->IsAlive() || other->isMoving())
    {
        _cleaveSpot.Has = false;
        return false;
    }
    PairSpotTest const test(me, creature, other);
    // A spot that no longer passes is the controller's to replace.
    if (!test.Usable(order->Position.X, order->Position.Y, order->Position.Z))
    {
        _cleaveSpot.Has = false;
        return false;
    }
    uint32 const now = getMSTime();
    _cleaveSpot.Has = true;
    _cleaveSpot.Target = creature->GetGUID();
    _cleaveSpot.Other = other->GetGUID();
    _cleaveSpot.X = order->Position.X;
    _cleaveSpot.Y = order->Position.Y;
    _cleaveSpot.Z = order->Position.Z;
    _cleaveSpot.Ms = now ? now : 1;

    float const away = me->GetExactDist2d(_cleaveSpot.X, _cleaveSpot.Y);
    bool const inPlace = test.ReachesBoth(me->GetPositionX(), me->GetPositionY()) && away <= 4.0f
        && !test.InHazard(me->GetPositionX(), me->GetPositionY()) && !test.InFront(me->GetPositionX(), me->GetPositionY());
    _cleaveSpot.InPlaceMs = inPlace ? (now ? now : 1) : 0;
    if (!_cleaveSpotLogMs || getMSTimeDiff(_cleaveSpotLogMs, now) >= 5000)
    {
        _cleaveSpotLogMs = now ? now : 1;
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "cleave").UInt("encounter", test.Policy ? test.Policy->DungeonEncounterId : 0)
            .UInt("order_id", order->Id).Str("target", creature->GetName()).Str("other", other->GetName())
            .Real("spot_x", _cleaveSpot.X).Real("spot_y", _cleaveSpot.Y).Real("spot_yd", away)
            .Real("target_yd", me->GetExactDist2d(creature)).Real("other_yd", me->GetExactDist2d(other))
            .Bool("in_place", inPlace).Emit();
    }
    if (inPlace && order->State == BotOrder::OrderState::Accepted)
        FireStandOrder(order->Id);
    MotionMaster* const motion = me->GetMotionMaster();
    if (!inPlace)
    {
        // A ground impact the straight walk to the spot runs through (the bot outside it, a point the encounter's detour
        // does not go round): the bot holds where it stands until it has landed, as the spell reaches it by its own reach.
        constexpr float GroundWalkMarginYd = 1.0f;
        float const fromX = me->GetPositionX();
        float const fromY = me->GetPositionY();
        float const walkX = _cleaveSpot.X - fromX;
        float const walkY = _cleaveSpot.Y - fromY;
        float const walkSq = walkX * walkX + walkY * walkY;
        BotHazard::Hazard const* crossed = nullptr;
        for (BotHazard::Hazard const& hazard : test.Hazards)
        {
            if (!hazard.Source || hazard.Frontal || !hazard.HasPoint)
                continue;
            float const rim = hazard.Radius + me->GetCombatReach() + GroundWalkMarginYd;
            if (std::hypot(fromX - hazard.PointX, fromY - hazard.PointY) <= rim)
                continue;
            float const t = walkSq > 0.0f
                ? std::clamp(((hazard.PointX - fromX) * walkX + (hazard.PointY - fromY) * walkY) / walkSq, 0.0f, 1.0f) : 0.0f;
            if (std::hypot(fromX + t * walkX - hazard.PointX, fromY + t * walkY - hazard.PointY) < rim)
            {
                crossed = &hazard;
                break;
            }
        }
        if (crossed)
        {
            MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
            if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
            {
                motion->MoveIdle();
                me->StopMoving();
            }
            _meleeChaseGenerator = nullptr;
            if (!_cleaveHoldLogMs || getMSTimeDiff(_cleaveHoldLogMs, now) >= 2000)
            {
                _cleaveHoldLogMs = now ? now : 1;
                BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "cleave_hold")
                    .UInt("encounter", test.Policy ? test.Policy->DungeonEncounterId : 0)
                    .UInt("spell", crossed->SpellId).Real("hazard_x", crossed->PointX).Real("hazard_y", crossed->PointY)
                    .Real("radius", crossed->Radius).Real("spot_x", _cleaveSpot.X).Real("spot_y", _cleaveSpot.Y).Emit();
            }
            FaceForAction(me, creature);
            return true;
        }
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        EncounterMoveTo(_cleaveSpot.X, _cleaveSpot.Y, _cleaveSpot.Z, "cleave_spot");
        return true;
    }
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    _meleeChaseGenerator = nullptr;
    FaceForAction(me, creature);
    return true;
}

void BotAI::UpdatePetCleaveSpot(Pet* pet)
{
    // The bodies of the two bosses (centres less both combat reaches) lie within this of one another.
    constexpr float CleaveGapYd = 10.0f;
    // The spot stands this share of the pet's melee range from each boss: a boss's step keeps it in reach.
    constexpr float CleaveReachShare = 0.8f;
    constexpr float CleaveSearchYd = 20.0f;
    constexpr float CleaveArriveYd = 1.5f;
    constexpr uint32 CleaveRepickMs = 1000;

    Unit* const victim = pet ? pet->GetVictim() : nullptr;
    // Off the spot the pet chases its victim again, as PetAI's attack does.
    auto const release = [&]()
    {
        if (!_petCleaveSpot.Has)
            return;
        _petCleaveSpot.Has = false;
        if (victim && victim->IsAlive() && pet->IsAlive()
            && pet->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != CHASE_MOTION_TYPE)
            pet->GetMotionMaster()->MoveChase(victim);
    };

    Creature* const creature = victim ? victim->ToCreature() : nullptr;
    if (!pet || pet->getPetType() != HUNTER_PET || !pet->IsAlive() || !me->IsInCombat() || !creature || !creature->IsAlive()
        || creature->isMoving() || !pet->IsInMap(creature))
    {
        release();
        return;
    }
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    if (!policy || policy->BossEntries.size() < 2
        || std::find(policy->BossEntries.begin(), policy->BossEntries.end(), creature->GetEntry()) == policy->BossEntries.end())
    {
        release();
        return;
    }
    Creature* other = nullptr;
    float otherGap = 0.0f;
    for (Creature* const boss : BotEncounter::EngagedBosses(me, *policy))
    {
        if (boss == creature || !boss->IsAlive() || boss->isMoving() || !pet->IsValidAttackTarget(boss))
            continue;
        float const gap = creature->GetExactDist2d(boss) - creature->GetCombatReach() - boss->GetCombatReach();
        if (gap <= CleaveGapYd && (!other || gap < otherGap))
        {
            other = boss;
            otherGap = gap;
        }
    }
    if (!other)
    {
        release();
        return;
    }

    float const reachTarget = pet->GetMeleeRange(creature) * CleaveReachShare;
    float const reachOther = pet->GetMeleeRange(other) * CleaveReachShare;
    auto const reachesBoth = [&](float px, float py, float pz)
    {
        return std::hypot(std::hypot(px - creature->GetPositionX(), py - creature->GetPositionY()), pz - creature->GetPositionZ()) <= reachTarget
            && std::hypot(std::hypot(px - other->GetPositionX(), py - other->GetPositionY()), pz - other->GetPositionZ()) <= reachOther;
    };
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    uint32 const now = getMSTime();
    if (!_petCleaveSpot.Has || getMSTimeDiff(_petCleaveSpot.Ms, now) >= CleaveRepickMs
        || !reachesBoth(_petCleaveSpot.X, _petCleaveSpot.Y, _petCleaveSpot.Z))
    {
        // The spots on the line through the two bosses' midpoint square to the line between them: the one nearest the
        // pet that reaches both and stands out of every ground hazard.
        float const mx = (creature->GetPositionX() + other->GetPositionX()) * 0.5f;
        float const my = (creature->GetPositionY() + other->GetPositionY()) * 0.5f;
        float const span = std::max(creature->GetExactDist2d(other), 0.1f);
        float const nx = -(other->GetPositionY() - creature->GetPositionY()) / span;
        float const ny = (other->GetPositionX() - creature->GetPositionX()) / span;
        float const pz = pet->GetPositionZ();
        bool found = false;
        float bestYd = 0.0f;
        float bx = 0.0f;
        float by = 0.0f;
        for (float along = -CleaveSearchYd; along <= CleaveSearchYd; along += 1.0f)
        {
            float const px = mx + nx * along;
            float const py = my + ny * along;
            if (!reachesBoth(px, py, pz) || EncounterSpotInHazard(me, hazards, policy, px, py))
                continue;
            float const yd = pet->GetExactDist2d(px, py);
            if (!found || yd < bestYd)
            {
                found = true;
                bestYd = yd;
                bx = px;
                by = py;
            }
        }
        if (!found)
        {
            release();
            return;
        }
        float bz = pz;
        pet->UpdateAllowedPositionZ(bx, by, bz);
        _petCleaveSpot.Has = true;
        _petCleaveSpot.X = bx;
        _petCleaveSpot.Y = by;
        _petCleaveSpot.Z = bz;
        _petCleaveSpot.Ms = now ? now : 1;
    }

    float const away = pet->GetExactDist2d(_petCleaveSpot.X, _petCleaveSpot.Y);
    if (!_petCleaveSpot.LogMs || getMSTimeDiff(_petCleaveSpot.LogMs, now) >= 5000)
    {
        _petCleaveSpot.LogMs = now ? now : 1;
        BotEvent("Combat", "pet", "cleave_spot").Bot(me).Str("pet", pet->GetName()).UInt("pet_entry", pet->GetEntry())
            .Str("target", creature->GetName()).Str("other", other->GetName()).Real("spot_yd", away)
            .Real("target_yd", pet->GetExactDist(creature)).Real("other_yd", pet->GetExactDist(other)).Emit();
    }
    MotionMaster* const motion = pet->GetMotionMaster();
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (away > CleaveArriveYd)
    {
        if (active != POINT_MOTION_TYPE)
            motion->MovePoint(0, _petCleaveSpot.X, _petCleaveSpot.Y, _petCleaveSpot.Z);
        return;
    }
    if (active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        pet->StopMoving();
    }
    if (!pet->HasInArc(float(M_PI) / 2.0f, creature))
        pet->SetFacingToObject(creature);
}

bool BotAI::UpdateEncounterMeleeRim(Unit* target)
{
    if (!target)
        return false;
    BotEncounter::NoGo noGo;
    if (!BotEncounter::ActiveNoGo(me, noGo))
        return false;

    float const clearance = me->GetCombatReach() + 1.0f;
    float const rim = noGo.Radius + clearance;
    float const targetYd = std::hypot(target->GetPositionX() - noGo.X, target->GetPositionY() - noGo.Y);
    float const reach = std::max(me->GetMeleeRange(target) - 1.0f, 1.5f);
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    // A target well clear of the disk and of every ground hazard of the fight: the ordinary chase. One beside a hazard
    // (a Latent Cultist's lasting area) is fought from a spot outside it.
    bool const nearDisk = targetYd <= rim + reach + 3.0f || BotEncounter::InsideNoGo(noGo, me->GetPositionX(), me->GetPositionY(), clearance);
    if (!nearDisk)
    {
        bool nearHazard = false;
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!hazard.Source || hazard.Frontal)
                continue;
            if (Creature const* const creature = hazard.Source->ToCreature(); creature && !hazard.HasPoint
                && std::find(noGo.Rule->BossEntries.begin(), noGo.Rule->BossEntries.end(), creature->GetEntry()) != noGo.Rule->BossEntries.end())
                continue;
            float cx = 0.0f;
            float cy = 0.0f;
            BotHazard::GetCentre(hazard, cx, cy);
            if (std::hypot(target->GetPositionX() - cx, target->GetPositionY() - cy)
                < hazard.Radius + me->GetCombatReach() + (hazard.HasPoint ? 0.0f : hazard.Source->GetCombatReach()) + reach + 2.0f)
            {
                nearHazard = true;
                break;
            }
        }
        if (!nearHazard)
            return false;
    }

    // The spot: behind the target when it fights someone else (its flank next), else on the side the bot comes from,
    // turned until it is outside the disk; each member a little apart from the others.
    Unit* const targetVictim = target->GetVictim();
    float base = (targetVictim && targetVictim != me) ? target->GetOrientation() + float(M_PI) : target->GetAbsoluteAngle(me);
    // On an instance whose controller plans the stand, the turn is the bot's melee stand order's.
    Optional<BotOrder::Order> const order = StandOrder(BotOrder::PositionRole::Melee);
    bool const ordered = order && order->Target == target->GetGUID();
    base += ordered ? order->Position.Bearing : (float(me->GetGUID().GetCounter() % 5) - 2.0f) * 0.2f;
    auto fireOrder = [&]()
    {
        if (ordered && order->State == BotOrder::OrderState::Accepted)
            FireStandOrder(order->Id);
    };
    // Close in at the target, as players stand at a large boss (its own reach puts the rim of a melee swing yards out):
    // a stand at the rim of the reach falls out of it at the target's first step.
    constexpr float MeleeRimStandYd = 5.0f;
    float const standYd = std::min(reach * 0.8f, MeleeRimStandYd);
    // A spot whose walkable surface lies more than a step above or below the target's feet is up the slope or ledge
    // beside it (an Echo of Jawae under the ledge over Nek'zali's floor): the walk to it climbs off the fight's floor and
    // the next chase routes over the ledge. Such spots are taken only when no spot round the target is on its floor.
    constexpr float SpotFloorStepYd = 2.0f;
    auto const offTargetFloor = [&](float px, float py) { return SpotOffTargetFloor(me, target, px, py, SpotFloorStepYd); };
    bool found = false;
    float x = 0.0f;
    float y = 0.0f;
    for (uint32 pass = 0; pass < 2 && !found; ++pass)
        for (uint32 step = 0; step <= 12 && !found; ++step)
            for (float const sign : { 1.0f, -1.0f })
            {
                if (step == 0 && sign < 0.0f)
                    continue;
                float const angle = base + sign * float(step) * float(M_PI) / 12.0f;
                float const px = target->GetPositionX() + std::cos(angle) * standYd;
                float const py = target->GetPositionY() + std::sin(angle) * standYd;
                if (BotEncounter::InsideNoGo(noGo, px, py, clearance) || EncounterSpotInHazard(me, hazards, noGo.Rule, px, py)
                    || (pass == 0 && offTargetFloor(px, py)))
                    continue;
                x = px;
                y = py;
                found = true;
                break;
            }
    char const* kind = "melee";
    bool reachSpot = false;
    if (!found)
    {
        // Every spot that near the target is inside the disk or a ground hazard: the nearest spot to the target still
        // within its melee reach (both combat reaches and 4/3, less a margin for the arrival and the target's own step),
        // outside the disk and every ground hazard by its own radius as the core measures it for the bot (an areatrigger
        // sphere and an area spell count the unit's combat reach) and half a yard.
        constexpr float ReachStandMargin = 1.0f;
        constexpr float HazardStandMargin = 0.5f;
        float const meleeReach = me->GetMeleeRange(target) - ReachStandMargin;
        float const dz = target->GetPositionZ() - me->GetPositionZ();
        float const reach2d = meleeReach > std::fabs(dz) ? std::sqrt(meleeReach * meleeReach - dz * dz) : 0.0f;
        float const diskClearance = me->GetCombatReach() + HazardStandMargin;
        for (uint32 pass = 0; pass < 2 && !found; ++pass)
            for (float yd = standYd; yd <= reach2d && !found; yd += 0.5f)
                for (uint32 step = 0; step <= 12 && !found; ++step)
                    for (float const sign : { 1.0f, -1.0f })
                    {
                        if ((step == 0 || step == 12) && sign < 0.0f)
                            continue;
                        float const angle = base + sign * float(step) * float(M_PI) / 12.0f;
                        float const px = target->GetPositionX() + std::cos(angle) * yd;
                        float const py = target->GetPositionY() + std::sin(angle) * yd;
                        if (BotEncounter::InsideNoGo(noGo, px, py, diskClearance)
                            || EncounterSpotInHazard(me, hazards, noGo.Rule, px, py, HazardStandMargin)
                            || (pass == 0 && offTargetFloor(px, py)))
                            continue;
                        x = px;
                        y = py;
                        found = true;
                        reachSpot = true;
                        kind = "reach";
                        break;
                    }
    }
    if (!found && nearDisk)
    {
        // No spot within the target's melee reach is outside the disk and the hazards (the stand line logs kind rim): the
        // rim nearest the target, turned along the rim until it is outside every ground hazard (a landing Anguished Echo
        // at her side).
        float const rimBase = targetYd > 0.5f ? std::atan2(target->GetPositionY() - noGo.Y, target->GetPositionX() - noGo.X)
            : std::atan2(me->GetPositionY() - noGo.Y, me->GetPositionX() - noGo.X);
        for (uint32 step = 0; step <= 6 && !found; ++step)
            for (float const sign : { 1.0f, -1.0f })
            {
                if (step == 0 && sign < 0.0f)
                    continue;
                float const angle = rimBase + sign * float(step) * float(M_PI) / 12.0f;
                float const px = noGo.X + std::cos(angle) * (rim + 0.5f);
                float const py = noGo.Y + std::sin(angle) * (rim + 0.5f);
                if (EncounterSpotInHazard(me, hazards, noGo.Rule, px, py))
                    continue;
                x = px;
                y = py;
                found = true;
                kind = "rim";
                break;
            }
    }
    if (!found)
    {
        // Every melee spot and every rim spot near the target is in a ground hazard: the bot stays out of it.
        uint32 const holdNow = getMSTime();
        if (_encounterStandKind != 6 || getMSTimeDiff(_encounterStandLogMs, holdNow) >= 5000)
        {
            _encounterStandKind = 6;
            _encounterStandLogMs = holdNow;
            BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "hazard_hold").UInt("encounter", noGo.Rule->DungeonEncounterId)
                .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Real("target_no_go_yd", targetYd)
                .Real("victim_yd", me->GetExactDist2d(target)).Emit();
        }
        MotionMaster* const holdMotion = me->GetMotionMaster();
        MovementGeneratorType const holdActive = holdMotion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (holdActive == CHASE_MOTION_TYPE || holdActive == FOLLOW_MOTION_TYPE)
        {
            holdMotion->MoveIdle();
            me->StopMoving();
        }
        _meleeChaseGenerator = nullptr;
        return true;
    }
    float const z = EncounterSpotFloor(me, x, y);

    uint32 const now = getMSTime();
    uint8 const kindKey = std::string_view(kind) == "melee" ? 2 : reachSpot ? 7 : 3;
    if (_encounterStandKind != kindKey || getMSTimeDiff(_encounterStandLogMs, now) >= 5000)
    {
        _encounterStandKind = kindKey;
        _encounterStandLogMs = now;
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", kind).UInt("encounter", noGo.Rule->DungeonEncounterId)
            .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Real("spot_x", x).Real("spot_y", y)
            .Real("spot_yd", me->GetExactDist2d(x, y)).Real("spot_no_go_yd", std::hypot(x - noGo.X, y - noGo.Y))
            .Real("no_go_yd", std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y)).Real("target_no_go_yd", targetYd)
            .Real("spot_target_yd", std::hypot(x - target->GetPositionX(), y - target->GetPositionY()))
            .Real("melee_range", me->GetMeleeRange(target)).Bool("in_reach", me->IsWithinMeleeRange(target)).Emit();
    }

    MotionMaster* const motion = me->GetMotionMaster();
    // A cast that holds the bot in place is not broken for a new spot while the bot's own place is still a stand: within
    // the target's melee reach, outside the disk and every ground hazard (the spot turns with the target).
    if (me->GetExactDist2d(x, y) > 1.0f && me->IsMovementPreventedByCasting() && me->IsWithinMeleeRange(target)
        && !BotEncounter::InsideNoGo(noGo, me->GetPositionX(), me->GetPositionY(), clearance)
        && !EncounterSpotInHazard(me, hazards, noGo.Rule, me->GetPositionX(), me->GetPositionY()))
        return true;
    // A bot already well within the target's melee reach, outside the disk and every ground hazard, whose walk to the spot
    // goes round the disk holds where it stands: the detour's rim waypoints, re-planned from each new place, walked it back
    // and forth beside Nek'zali with the target in reach the whole time.
    constexpr float ReachHoldMarginYd = 1.5f;
    if (me->GetExactDist2d(x, y) > 1.0f && me->GetExactDist(target) <= me->GetMeleeRange(target) - ReachHoldMarginYd
        && !BotEncounter::InsideNoGo(noGo, me->GetPositionX(), me->GetPositionY(), clearance)
        && !EncounterSpotInHazard(me, hazards, noGo.Rule, me->GetPositionX(), me->GetPositionY()))
    {
        float dx = x;
        float dy = y;
        float dz = z;
        if (BotEncounter::DetourFor(me, dx, dy, dz))
        {
            if (getMSTimeDiff(_encounterReachHoldLogMs, now) >= 5000)
            {
                _encounterReachHoldLogMs = now;
                BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "reach_hold").UInt("encounter", noGo.Rule->DungeonEncounterId)
                    .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Real("spot_x", x).Real("spot_y", y)
                    .Real("detour_x", dx).Real("detour_y", dy).Real("spot_yd", me->GetExactDist2d(x, y))
                    .Real("victim_yd", me->GetExactDist(target)).Real("melee_range", me->GetMeleeRange(target))
                    .Real("no_go_yd", std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y)).Emit();
            }
            MovementGeneratorType const holdActive = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
            if (holdActive == CHASE_MOTION_TYPE || holdActive == POINT_MOTION_TYPE || holdActive == FOLLOW_MOTION_TYPE)
            {
                motion->MoveIdle();
                me->StopMoving();
            }
            _meleeChaseGenerator = nullptr;
            FaceForAction(me, target);
            fireOrder();
            return true;
        }
    }
    if (me->GetExactDist2d(x, y) > 1.0f)
    {
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        EncounterMoveTo(x, y, z, kind);
        return true;
    }
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    FaceForAction(me, target);
    fireOrder();
    return true;
}

bool BotAI::HoldEncounterStandUntargeted()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterStand);
    if (!me->IsAlive() || !me->IsInCombat() || sBotLfgMgr->IsPartyTank(me))
        return false;
    CombatPosture const posture = ResolveCombatPosture(me);
    if (posture == CombatPosture::Melee)
        return false;
    BotEncounter::NoGo noGo;
    if (!BotEncounter::ActiveNoGo(me, noGo) || !noGo.Boss || !noGo.Boss->IsAlive() || noGo.Rule->Stand.RangedYd <= 0.0f)
        return false;
    // The target the assist still keeps (a threat hold, a held opener) places the slot as it did while the bot fought it;
    // with none, the boss does.
    Unit* const kept = _assistTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, _assistTarget);
    return UpdateEncounterRoleStand(kept && kept->IsAlive() ? kept : noGo.Boss, posture);
}

bool BotAI::UpdateEncounterRoleStand(Unit* target, CombatPosture posture)
{
    if (!target || posture == CombatPosture::Melee || sBotLfgMgr->IsPartyTank(me))
        return false;
    BotEncounter::NoGo noGo;
    if (!BotEncounter::ActiveNoGo(me, noGo) || noGo.Rule->Stand.RangedYd <= 0.0f)
        return false;
    Group* const group = me->GetGroup();
    if (!group)
        return false;

    bool const healer = posture == CombatPosture::Healer;
    // A healer whose heals come from its damage (Discipline's Atonement) needs its target in reach as a damage dealer
    // does: its slot reaches the boss or a shield's add, not a walking add (it crosses the room and is gone in seconds)
    // nor a pack left over from before the pull; its heal reach stays the reach it measures by.
    bool const reachTarget = !healer || (me->GetPrimarySpecialization() == ChrSpecialization::PriestDiscipline
        && (target == noGo.Boss || (BotEncounter::IsPriorityAddInCombat(target) && !BotEncounter::IsWalkingSpreadAdd(target))));
    float const reach = healer ? sBotRotationMgr->HealRange(me) : PostureReach(me, CombatPosture::Ranged);
    float const radius = healer ? noGo.Rule->Stand.HealerYd : noGo.Rule->Stand.RangedYd;
    float const arc = healer ? noGo.Rule->Stand.HealerArc : noGo.Rule->Stand.RangedArc;

    // A ranged damage dealer on a boss whose shield comes from adds that already fight (the Echoes of Jawae before the
    // Tether of Awakening lands) stands where it also reaches the shield's add that dies first (the one summoned first,
    // which the Skull takes when the shield lands): the dealer keeps on the boss until then and turns to the add without
    // a walk.
    Unit* next = nullptr;
    if (reachTarget && !healer && target == noGo.Boss)
    {
        Creature* boss = nullptr;
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
        if (policy && policy->BossShieldAura && boss == target && !boss->HasAura(policy->BossShieldAura))
            for (uint32 entry : policy->PriorityAdds)
            {
                if (std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), entry) != policy->SpreadAdds.end())
                    continue;
                std::list<Creature*> found;
                BotPerf::Timed(BotPerf::Id::EncounterCasterScan, [&] { me->GetCreatureListWithEntryInGrid(found, entry, EncounterSearchYards); });
                for (Creature* add : found)
                    if (BotEncounter::IsPriorityAddInCombat(add) && me->IsValidAttackTarget(add)
                        && (!next || add->GetGUID().GetCounter() < next->GetGUID().GetCounter()))
                        next = add;
                if (next)
                    break;
            }
    }
    auto const reaches = [&](float px, float py, float pz)
    {
        return target->GetExactDist(px, py, pz) - target->GetCombatReach() <= reach - 1.0f
            && (!next || next->GetExactDist(px, py, pz) - next->GetCombatReach() <= reach - 1.0f);
    };

    // The slot: the members of this posture in guid order over the arc centred on the stand's bearing.
    std::vector<ObjectGuid> same;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->IsAlive() && member->IsInMap(me)
            && !sBotLfgMgr->IsPartyTank(member) && ResolveCombatPosture(member) == posture)
            same.push_back(member->GetGUID());
    std::sort(same.begin(), same.end());
    auto const self = std::find(same.begin(), same.end(), me->GetGUID());
    if (self == same.end())
        return false;
    std::size_t const rank = std::size_t(self - same.begin());
    float const offset = same.size() > 1 ? -arc + 2.0f * arc * float(rank) / float(same.size() - 1) : 0.0f;
    float bearing = noGo.Rule->Stand.Bearing + offset;
    // On an instance whose controller plans the stand, the slot is the bot's stand order's.
    Optional<BotOrder::Order> const order = StandOrder(healer ? BotOrder::PositionRole::Healer : BotOrder::PositionRole::Ranged);
    if (order)
        bearing = order->Position.Bearing;

    // A slot in a ground hazard (a Latent Cultist left on the floor), or on the way a walking hazard (a Latent Cultist
    // circling the well with its area, a Restless Amani) takes over the next EncounterStandSweepMs, moves along the arc or out from it.
    constexpr uint32 EncounterStandSweepMs = 3000;
    // The bot's own spot counts as in a walking hazard EncounterStandHereSweepMs before the hazard reaches it.
    constexpr uint32 EncounterStandHereSweepMs = 1000;
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    bool found = false;
    float x = 0.0f;
    float y = 0.0f;
    float z = me->GetPositionZ();
    for (float const radial : { 0.0f, 3.0f, -3.0f, 6.0f, -6.0f })
    {
        for (float const turn : { 0.0f, 0.12f, -0.12f, 0.24f, -0.24f, 0.36f, -0.36f })
        {
            float const px = noGo.X + std::cos(bearing + turn) * (radius + radial);
            float const py = noGo.Y + std::sin(bearing + turn) * (radius + radial);
            if (BotEncounter::InsideNoGo(noGo, px, py, me->GetCombatReach() + 1.0f)
                || EncounterSpotHazardAhead(me, hazards, noGo.Rule, px, py, EncounterStandSweepMs))
                continue;
            // A damage dealer's slot reaches its target, in three dimensions (a walking add on the raised ground round
            // the hall is yards above the floor the slot is on); a healer's is on the raid's side whatever its target.
            if (reachTarget && !reaches(px, py, z))
                continue;
            x = px;
            y = py;
            found = true;
            break;
        }
        if (found)
            break;
    }
    // A shield's add (an Echo of Jawae) no spot near the bot's own slot reaches: the ring spot nearest the bot that reaches
    // it and sees it, anywhere along the arc and up to EncounterStandWideOutYd out from it, becomes the bot's slot while the
    // add is its target. The ring's ends reach the adds that stand apart round the room; the bot walks along the ring to
    // one rather than leave it.
    if (!found && reachTarget && (next || (BotEncounter::IsPriorityAddInCombat(target) && !BotEncounter::IsWalkingSpreadAdd(target))))
    {
        constexpr float EncounterStandWideStep = 0.06f;
        constexpr float EncounterStandWideOutYd = 12.0f;
        std::vector<std::tuple<float, float, float, float>> wide;
        for (float turn = -arc - 0.6f; turn <= arc + 0.6f; turn += EncounterStandWideStep)
            for (float const radial : { 0.0f, 3.0f, -3.0f, 6.0f, 9.0f, EncounterStandWideOutYd })
            {
                float const angle = noGo.Rule->Stand.Bearing + turn;
                float const px = noGo.X + std::cos(angle) * (radius + radial);
                float const py = noGo.Y + std::sin(angle) * (radius + radial);
                if (!reaches(px, py, z))
                    continue;
                wide.emplace_back(me->GetExactDist2d(px, py), px, py, angle);
            }
        std::sort(wide.begin(), wide.end());
        for (auto const& [yd, px, py, angle] : wide)
        {
            if (BotEncounter::InsideNoGo(noGo, px, py, me->GetCombatReach() + 1.0f)
                || EncounterSpotHazardAhead(me, hazards, noGo.Rule, px, py, EncounterStandSweepMs)
                || !target->IsWithinLOS(px, py, EncounterSpotFloor(me, px, py) + 2.0f))
                continue;
            x = px;
            y = py;
            bearing = angle;
            found = true;
            break;
        }
    }
    auto release = [&](char const* why)
    {
        if (!_roleStandReleased)
            BotEvent("Combat", "encounter", "stand_release").Bot(me).Str("kind", healer ? "healer" : "ranged").Str("why", why)
                .Str("target", target->GetName()).UInt("target_entry", target->GetEntry()).Real("target_yd", me->GetExactDist2d(target)).Emit();
        _roleStandReleased = true;
        _roleStandWalking = false;
        _roleStandHeld = false;
        return false;
    };
    // A damage dealer's walking add that no slot on the arc reaches is given back to the dealers that reach it (as the
    // stand picker gives one back, `BOT_STAND_GIVEN_BACK_MS`): the bot keeps its stand and takes the boss or an add it
    // reaches, rather than leave the ring to walk after the add.
    auto giveBack = [&](char const* why)
    {
        uint32 const at = getMSTime();
        for (auto itr = _standGivenBack.begin(); itr != _standGivenBack.end();)
            itr = getMSTimeDiff(itr->second, at) >= BOT_STAND_GIVEN_BACK_MS ? _standGivenBack.erase(itr) : std::next(itr);
        _standGivenBack[target->GetGUID()] = at ? at : 1;
        BotEvent("Combat", "target", "stand_given_back").Bot(me).Str("unit", target->GetName()).UInt("entry", target->GetEntry())
            .Str("reason", why).Real("distance", me->GetExactDist(target)).Real("dz", me->GetPositionZ() - target->GetPositionZ())
            .Str("by", "role_stand").Emit();
        if (_assistTarget == target->GetGUID())
            StopPartyAssist("no stand slot reaches the walking add: it is given back to the dealers that reach it");
        me->AttackStop();
        MotionMaster* const holdMotion = me->GetMotionMaster();
        MovementGeneratorType const holdActive = holdMotion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (holdActive == CHASE_MOTION_TYPE || holdActive == FOLLOW_MOTION_TYPE)
        {
            holdMotion->MoveIdle();
            me->StopMoving();
        }
        return true;
    };
    bool slotOk = found;
    if (found)
    {
        z = EncounterSpotFloor(me, x, y);
        slotOk = !reachTarget || target->IsWithinLOS(x, y, z + 2.0f);
    }

    // The bot holds the spot it stands on while that spot is outside the no-go disk and every ground hazard, its target
    // is in reach and sight from it (a healer: anywhere) and it is within EncounterStandHoldYd of its slot: the slot
    // shifts with the target, the hazards and the living members, and a walk to it stops the cast or channel under way.
    constexpr float EncounterStandHoldYd = 14.0f;
    float const clearance = me->GetCombatReach() + 1.0f;
    // The hold distance is measured from the slot's own point on the arc: the spot a hazard moves the slot to changes
    // with every hazard.
    float const baseX = noGo.X + std::cos(bearing) * radius;
    float const baseY = noGo.Y + std::sin(bearing) * radius;
    auto nearSlot = [&](float px, float py) { return std::hypot(px - baseX, py - baseY) <= EncounterStandHoldYd; };
    bool const hereNoGo = BotEncounter::InsideNoGo(noGo, me->GetPositionX(), me->GetPositionY(), clearance);
    // A scripted impact still in flight is no reason to leave the spot the bot stands on (the hazard escape walks it out
    // once it is due); a new slot stays clear of it.
    std::vector<BotHazard::Hazard> dueHazards;
    dueHazards.reserve(hazards.size());
    for (BotHazard::Hazard const& hazard : hazards)
        if (!BotHazard::ImpactNotDue(me, hazard))
            dueHazards.push_back(hazard);
    BotHazard::Hazard const* const hereHazardAt = EncounterSpotHazardAhead(me, dueHazards, noGo.Rule, me->GetPositionX(), me->GetPositionY(),
        EncounterStandHereSweepMs);
    bool const hereHazard = hereHazardAt != nullptr;
    bool const hereReach = !reachTarget || reaches(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
    bool const hereLos = !reachTarget || me->IsWithinLOSInMap(target);
    // A damage dealer that a move outside the stand carried off where it stood (a hazard escape, a soak) keeps the spot
    // it was carried to while that spot is clear and its target is in reach and sight from it, however far off its slot:
    // the walk back would stop its casting for a spot it does not need. The spot is held until the target changes or
    // the spot fails; then the bot walks to its slot as before.
    float const carriedYd = _roleStandStood ? std::hypot(me->GetPositionX() - _roleStandStoodX, me->GetPositionY() - _roleStandStoodY) : 0.0f;
    bool const hereClear = !hereNoGo && !hereHazard && hereReach && hereLos;
    bool const hereNearSlot = nearSlot(me->GetPositionX(), me->GetPositionY());
    bool const looseHold = !healer && reachTarget && hereClear && !hereNearSlot && _roleStandStood && !_roleStandWalking
        && target->GetGUID() == _roleStandStoodTarget && (carriedYd > 3.0f || _roleStandLoose);
    bool const hereOk = hereClear && (hereNearSlot || looseHold);
    uint32 const encounterId = noGo.Rule->DungeonEncounterId;
    if (_roleStandHeld && _roleStandHeldEncounter != encounterId)
        _roleStandHeld = false;
    bool const heldOk = _roleStandHeld
        && !BotEncounter::InsideNoGo(noGo, _roleStandHeldX, _roleStandHeldY, clearance)
        && !EncounterSpotHazardAhead(me, dueHazards, noGo.Rule, _roleStandHeldX, _roleStandHeldY, EncounterStandSweepMs)
        && (!reachTarget || (reaches(_roleStandHeldX, _roleStandHeldY, _roleStandHeldZ)
            && target->IsWithinLOS(_roleStandHeldX, _roleStandHeldY, _roleStandHeldZ + 2.0f)))
        && nearSlot(_roleStandHeldX, _roleStandHeldY);

    // A walk the bot's own spot forced (a hazard, the disk, its target out of reach or sight) runs to the spot it walks
    // to; any other walk stops where the bot first stands well enough.
    bool const arrived = _roleStandHeld && me->GetExactDist2d(_roleStandHeldX, _roleStandHeldY) <= 2.0f;
    bool standHere = hereOk && (!_roleStandWalking || !_roleStandWalkForced || arrived);
    float destX = x;
    float destY = y;
    float destZ = z;
    if (standHere)
    {
        _roleStandHeld = true;
        _roleStandHeldEncounter = encounterId;
        _roleStandHeldX = me->GetPositionX();
        _roleStandHeldY = me->GetPositionY();
        _roleStandHeldZ = me->GetPositionZ();
    }
    else if (heldOk)
    {
        destX = _roleStandHeldX;
        destY = _roleStandHeldY;
        destZ = _roleStandHeldZ;
        standHere = arrived;
    }
    else if (slotOk)
    {
        _roleStandHeld = true;
        _roleStandHeldEncounter = encounterId;
        _roleStandHeldX = x;
        _roleStandHeldY = y;
        _roleStandHeldZ = z;
    }
    else if (!healer && !hereHazard && !hereNoGo && BotEncounter::IsWalkingSpreadAdd(target))
        return giveBack(found ? "slot_no_los" : "no_slot");
    else
        return release(found ? "slot_no_los" : "no_slot");
    _roleStandReleased = false;
    if (order && order->State == BotOrder::OrderState::Accepted && standHere)
        FireStandOrder(order->Id);

    uint32 const now = getMSTime();
    uint8 const kindKey = healer ? 5 : 4;
    if (_encounterStandKind != kindKey || getMSTimeDiff(_encounterStandLogMs, now) >= 5000)
    {
        _encounterStandKind = kindKey;
        _encounterStandLogMs = now;
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", healer ? "healer" : "ranged").UInt("encounter", encounterId)
            .Str("target", target->GetName()).UInt("rank", uint32(rank)).UInt("of", uint32(same.size())).Real("spot_x", x).Real("spot_y", y)
            .Real("spot_yd", me->GetExactDist2d(x, y)).Real("held_x", _roleStandHeldX).Real("held_y", _roleStandHeldY)
            .Real("held_yd", me->GetExactDist2d(_roleStandHeldX, _roleStandHeldY)).Real("spot_no_go_yd", std::hypot(x - noGo.X, y - noGo.Y))
            .Real("no_go_yd", std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y)).Real("target_yd", target->GetExactDist2d(destX, destY)).Emit();
    }

    MotionMaster* const motion = me->GetMotionMaster();
    // Out of the disk and every hazard, a walk (or the rest of one) waits for the cast or channel under way to end, as the
    // walk would stop it.
    if (!standHere && !hereHazard && !hereNoGo && me->IsMovementPreventedByCasting())
    {
        if (!_roleStandDeferred)
            BotEvent("Combat", "encounter", "stand_defer").Bot(me).Str("kind", healer ? "healer" : "ranged")
                .Bool("here_reach", hereReach).Bool("here_los", hereLos).Real("dest_yd", me->GetExactDist2d(destX, destY)).Emit();
        _roleStandDeferred = true;
        return true;
    }
    _roleStandDeferred = false;
    if (!standHere)
    {
        // A bot released from its stand on a navmesh island is left to the stand picker's island exit for a while: the
        // walk would only be started and released again on every tick.
        constexpr uint32 EncounterStandIslandHoldMs = 2000;
        if (_roleStandIslandMs && getMSTimeDiff(_roleStandIslandMs, now) < EncounterStandIslandHoldMs)
            return false;
        _roleStandIslandMs = 0;
        if (!_roleStandWalking)
        {
            // What starts this walk: the bot's own spot failing (a hazard, the disk, its target out of reach or
            // sight), a move that carried it off where it stood, or the slot shifting past the hold distance.
            bool const targetChanged = _roleStandStood && target->GetGUID() != _roleStandStoodTarget;
            bool const membersChanged = _roleStandStood && (uint32(rank) != _roleStandStoodRank || uint32(same.size()) != _roleStandStoodOf);
            bool const hazardsChanged = _roleStandStood && uint32(hazards.size()) != _roleStandStoodHazards;
            float const offYd = _roleStandStood ? std::hypot(me->GetPositionX() - _roleStandStoodX, me->GetPositionY() - _roleStandStoodY) : 0.0f;
            char const* trigger = "first";
            if (hereHazard)
                trigger = "hazard";
            else if (hereNoGo)
                trigger = "no_go";
            else if (!_roleStandStood)
                trigger = "first";
            else if (offYd > 3.0f)
                trigger = "displacement";
            else if (!hereReach || !hereLos)
                trigger = targetChanged ? "target_reach_los" : "reach_los";
            else if (membersChanged)
                trigger = "member_list";
            else if (hazardsChanged)
                trigger = "hazard_slot";
            else if (targetChanged)
                trigger = "target_slot";
            else
                trigger = "slot_other";
            BotEvent("Combat", "encounter", "stand_walk").Bot(me).Str("kind", healer ? "healer" : "ranged").Str("trigger", trigger)
                .UInt("encounter", encounterId).Str("target", target->GetName()).UInt("target_entry", target->GetEntry())
                .Real("slot_yd", slotOk ? me->GetExactDist2d(x, y) : -1.0f).Real("dest_yd", me->GetExactDist2d(destX, destY)).Real("off_yd", offYd)
                .Bool("to_held", heldOk).Bool("here_hazard", hereHazard).Bool("here_no_go", hereNoGo)
                .UInt("hazard_spell", hereHazardAt ? hereHazardAt->SpellId : 0)
                .UInt("hazard_entry", hereHazardAt && hereHazardAt->Source->ToCreature() ? hereHazardAt->Source->GetEntry() : 0)
                .Bool("hazard_walking", hereHazardAt && EncounterHazardCarrier(*hereHazardAt))
                .Bool("here_reach", hereReach).Bool("here_los", hereLos).Bool("target_changed", targetChanged)
                .Bool("members_changed", membersChanged).Bool("hazards_changed", hazardsChanged)
                .UInt("rank", uint32(rank)).UInt("of", uint32(same.size())).UInt("hazards", uint32(hazards.size()))
                .Bool("casting", me->HasUnitState(UNIT_STATE_CASTING)).Emit();
            _roleStandWalking = true;
            _roleStandWalkForced = hereHazard || hereNoGo || !hereReach || !hereLos;
        }
        // A bot on a navmesh island (a ledge it was carried onto): the path to its spot stops short of it at the
        // island's edge, and the move would hold the bot there. The stand picker (`UpdateStandSpot`) takes it off the
        // island.
        if (!me->isMoving())
        {
            PathGenerator path(me);
            path.CalculatePath(destX, destY, destZ, false);
            Movement::PointsArray const& points = path.GetPath();
            if ((path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE))
                && (points.empty() || std::hypot(points.back().x - destX, points.back().y - destY) > 5.0f))
            {
                if (!healer && BotEncounter::IsWalkingSpreadAdd(target))
                    return giveBack("island");
                _roleStandIslandMs = now ? now : 1;
                return release("island");
            }
        }
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        StopFollow();
        EncounterMoveTo(destX, destY, destZ, healer ? "healer_stand" : "ranged_stand");
        return true;
    }
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    if (looseHold && !_roleStandLoose)
        BotEvent("Combat", "encounter", "stand_loose").Bot(me).Str("kind", "ranged").Str("target", target->GetName())
            .Real("carried_yd", carriedYd).Real("slot_yd", std::hypot(me->GetPositionX() - baseX, me->GetPositionY() - baseY)).Emit();
    _roleStandLoose = looseHold;
    _roleStandWalking = false;
    _roleStandStood = true;
    _roleStandStoodX = me->GetPositionX();
    _roleStandStoodY = me->GetPositionY();
    _roleStandStoodTarget = target->GetGUID();
    _roleStandStoodRank = uint32(rank);
    _roleStandStoodOf = uint32(same.size());
    _roleStandStoodHazards = uint32(hazards.size());
    return true;
}
