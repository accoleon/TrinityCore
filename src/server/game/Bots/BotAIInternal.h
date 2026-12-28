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

// The constants, types and helpers more than one BotAI*.cpp part uses: the types, templates and constants
// are defined here, the functions are declared here and defined in BotAIInternal.cpp. Only
// BotAI*.cpp include this header.

#ifndef TRINITYCORE_BOT_AI_INTERNAL_H
#define TRINITYCORE_BOT_AI_INTERNAL_H

#include "BotAI.h"
#include "BotConfig.h"
#include "BotIds.h"
#include "BotPerf.h"
#include "BotOmniumFolio.h"
#include "DB2Structure.h"
#include "Vehicle.h"
#include <mutex>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include "BotPerf.h"
#include "BotSteer.h"
#include "BotArchaeologyMgr.h"
#include "BotPreyMgr.h"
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

namespace BotAIDetail
{
    bool HoldsItsGround(Creature* boss);


    // Follow directly behind the leader, like a pet/summon does. This is the
    // *centre* of the party's slot arc: a lone follower still walks exactly here.
    constexpr float BOT_FOLLOW_ANGLE = float(M_PI);
    /// The follow and melee chase gates re-test their point this often; the follow gate tests at most this
    /// many alternative points per test; a `resume` follow row is written at most this often.
    constexpr uint32 BOT_FOLLOW_GATE_TEST_MS = 500;
    // A per-bot mechanic's movement claim outlives the tick that took it by this much: it is re-taken every tick the
    // mechanic lasts and released the tick it ends, so the hold only bounds a claim whose layer stopped being ticked.
    constexpr uint32 MOVE_CLAIM_HOLD_MS = 1500;


    // ... and the inner edge of that stand-off, as a share of the distance. The
    // band - not the distance alone - is what holds it: `ChaseRange` with a
    // minimum walks the bot back out while it is inside it, so a mob that jumps
    // the mage is kept at arm's length instead of being hugged into melee range.
    constexpr float BOT_COMBAT_BAND_MIN = 0.8f;
    bool KeepsCombatBand(Unit const* unit);

    constexpr uint32 BOT_SIGHT_BLOCKED_FORGET_MS = 30000;
    // A walking add the stand found no spot for is left this long (`BotAI::UpdateStandSpot`); it walks on meanwhile.
    constexpr uint32 BOT_STAND_GIVEN_BACK_MS = 10000;

    // A melee damage dealer's spot behind a target that is busy with someone else:
    // `ChaseAngle` is relative to the target's facing, so pi is its back, and the tolerance is the
    // quarter turn the ranged band's bearing uses as well.
    constexpr float BOT_MELEE_BEHIND_TOLERANCE = float(M_PI_4);

    // ... and how often a ranged stand-off that the enemy has walked *inside* is
    // re-issued. The band is a chase range, and a chase generator owns the movement
    // slot until something replaces it - it does not re-read its range when the
    // enemy closes, so a band only ever issued while no chase is active can never
    // be re-established (the live "healer in melee": `fights 'Vicious Thug' from
    // range (24.0-30.0 yd): 0.5 yd`). Re-issuing is throttled rather than per tick
    // so the bot is not replanning its way out while it is already walking.
    constexpr uint32 BOT_COMBAT_BAND_RETRY_MS = 1000;
    bool BotEyesMeetAt(Map const* map, PhaseShift const& phase, float x, float y, float ez, float ux, float uy, float uz);

    bool BotEyesMeet(Map const* map, PhaseShift const& phase, float x, float y, float ez, Unit const* unit);


    // A melee damage dealer's spots around its victim, relative to the victim's facing, in order: behind
    // (out of its frontal cleave), then 45 degrees off it either side, then the flanks. None is inside the 120-degree front
    // arc; the side spots hold a tighter tolerance so the chase never drifts into it.
    constexpr float BOT_DPS_MELEE_SIDE_TOLERANCE = float(M_PI) / 8.0f;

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

    using BotIds::IsRealPlayer;
    constexpr float BOT_ENGAGE_RANGE_MARGIN = 2.5f;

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
    FollowSlot ResolveFollowSlot(Player* me, Unit const* anchor);

    /// A stop's floor lies within this of the anchor's z.
    constexpr float BOT_STOP_Z_YD = 5.0f;
    /// A candidate this close (2D) to another member or another member's claimed spot is drawn again.
    constexpr float BOT_STOP_SPREAD_YD = 0.3f;
    void StandWalkDest(Player* bot, float& x, float& y, float& z, bool hazards = true);

    bool SpotOffTargetFloor(Player* bot, Unit const* target, float x, float y, float stepYd);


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
    constexpr uint32 BOT_HAZARD_SPOT_QUERIES = 6;
    /// The spots asked for a way out of a creature's cast area lie this far apart, as long as there are such spots.
    constexpr float BOT_HAZARD_SPOT_SPREAD_YD = 6.0f;
    /// The best spots out of a lasting ground area that are asked in their order before the others are asked that far apart.
    constexpr std::size_t BOT_HAZARD_GROUND_SPOTS_FIRST = 4;
    /// A spot refused for an un-engaged creature's aggro radius asks no path: this many of them count as one asked spot.
    constexpr uint32 BOT_HAZARD_GATE_REFUSALS_PER_QUERY = 4;
    /// A melee damage dealer's escape that gives up its victim's reach: how much farther than the nearest way out a spot in
    /// melee reach of a creature of the pack may be and still come first, and how far inside that reach it has to lie.
    constexpr float BOT_HAZARD_PACK_REACH_EXTRA_YD = 10.0f;
    constexpr float BOT_HAZARD_PACK_REACH_SLACK_YD = 0.75f;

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
        bool Ordered = false;           // the summoner its focus order names, whatever it strikes now
    };
    VictimHold GetVictimHold(Player* bot);


    /// Why the spots a refused escape asked were not usable (`EscapeSpotUsable`), for the refusal line.
    struct SpotRejects
    {
        uint32 Move = 0;    // inside an un-engaged hostile's aggro radius (dungeon run)
        uint32 Path = 0;    // no complete path
        uint32 CutOff = 0;  // of them, those refused by `EscapeGround::CutOff`: they cost the search no path
        uint32 Long = 0;    // the path is much longer than the straight line
        uint32 Los = 0;     // no line of sight to the victim from the spot (ranged)
        uint32 Late = 0;    // a usable spot the bot cannot reach before the cast lands
        uint32 Floor = 0;   // no path leads back from it (`BotFloor::StepRefused`)
        uint32 Liquid = 0;  // in a liquid that hurts the bot (a lava or venom surface the navmesh walks)
        uint32 Strike = 0;  // the walk there is inside an announced strike at a point as it lands
        // The first path rejection: the spot, its floor, the path type and where the path ended.
        bool HasPath = false;
        float PathX = 0.0f, PathY = 0.0f, PathZ = 0.0f, EndX = 0.0f, EndY = 0.0f, EndZ = 0.0f;
        uint32 PathType = 0;
    };
    float EncounterSpotFloor(Player* bot, float x, float y);

    /// The speeds (yd/s) \a info throws the units around its caster with; none for a spell that throws nobody.
    struct RadialKnock
    {
        float SpeedXY = 0.0f;
        float SpeedZ = 0.0f;

        /// The flight over level ground.
        float LevelYd() const;
    };
    RadialKnock RadialKnockOf(SpellInfo const* info);

    /// The creatures around \a bot that no party fights yet and that would join: each with the distance it notices the bot at.
    struct RestingReach
    {
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        float Radius = 0.0f;
    };
    /// \a carriedYd: the radius of an area the bot takes along, which wakes them from farther off than they notice it.
    std::vector<RestingReach> RestingReaches(Player* bot, float carriedYd = 0.0f);
    /// Where \a knock, cast at (\a fromX, \a fromY), carries a member that stands at (\a x, \a y): over a floor that falls away it flies on.
    Position ThrowLanding(Player* bot, RadialKnock const& knock, float fromX, float fromY, float x, float y);
    /// Whether \a knock, cast at (\a fromX, \a fromY), throws a member that stands at (\a x, \a y) to a place where one of \a resting notices it.
    bool ThrownToResting(Player* bot, std::vector<RestingReach> const& resting, RadialKnock const& knock, float fromX, float fromY, float x, float y);

    bool EscapeSpotUsable(Player* bot, VictimHold const& hold, float x, float y, float& z, SpotRejects* rejects = nullptr,
        float* pathYd = nullptr);

    /// The ground the walks out of one danger can use, for a search that asks about many spots round the bot. A spot past a drop or a wall
    /// has no way to it from anywhere here, and all spots of one side can be such spots: \a CutOff names them without a path search, so the
    /// search's count of paths is left for the other sides.
    constexpr float ESCAPE_GROUND_YD = 30.0f;
    class EscapeGround
    {
    public:
        /// \a farthestYd: the straight distance of the farthest spot that is asked about; one farther off is never cut off.
        EscapeGround(Player* bot, float farthestYd) : _bot(bot), _farthestYd(farthestYd) { }
        bool CutOff(float x, float y);

    private:
        Player* _bot;
        float _farthestYd;
        std::optional<PathGenerator> _path;
        PathGenerator::JoinedGround _ground;
    };

    float AngleOffDeg(float a, float b);

    constexpr float EncounterSearchYards = 150.0f;
    bool EncounterSpotInHazard(Player* bot, std::vector<BotHazard::Hazard> const& hazards, BotEncounter::Policy const* policy,
        float x, float y, float margin = 1.0f);

    Unit const* EncounterHazardCarrier(BotHazard::Hazard const& hazard);

    BotHazard::Hazard const* EncounterSpotHazardAhead(Player* bot, std::vector<BotHazard::Hazard> const& hazards,
        BotEncounter::Policy const* policy, float x, float y, uint32 aheadMs, float margin = 1.0f);


    /// Who spends a row and on which walk.
    enum class WalkUse : uint8
    {
        Any,    // any bot but the party tank, on any walk of at least MinYd
        Melee,  // the same, and the party tank too when Tank is set (its approach walk to its victim only)
        Urgent, // only on an urgent walk (a sweeping beam that catches the bot at its run speed)
    };

    /// Why a moving tick of a fight walk did not ask the table: a chase or follow already within melee reach of its target
    /// (or no target), its gap and spline both under FIGHT_WALK_MIN_YD, another generator's spline (and its walk's target)
    /// ending under that, a finalized spline, a moved tick with no moving flag (a teleport), or a flight it was thrown into.
    enum class FightWalkNoAsk : uint8 { InReach, GapShort, LegShort, SplineDone, NotMoving, Thrown };
    float SplineLeftYd(Player const* bot);

}

using namespace BotAIDetail;

#endif
