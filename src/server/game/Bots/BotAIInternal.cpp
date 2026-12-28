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

#include "BotAIInternal.h"
#include "BotAI.h"
#include "BotGroundWalk.h"
#include "BotHazardMgr.h"
#include "BotLfgMgr.h"
#include "BotTurnMemo.h"
#include "BotDungeonMgr.h"
#include "BotEncounter.h"
#include "BotEncounterBoss.h"
#include "BotFloor.h"
#include "BotPerf.h"
#include "BotTankOrders.h"
#include "BotThrowLanding.h"

namespace
{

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

    // The arc a party's followers spread over, centred on BOT_FOLLOW_ANGLE: a
    // quarter turn each way from directly behind, so every slot stays behind the
    // leader. `MoveFollow` puts a follower at `Bot.Follow.Distance` plus both
    // combat reaches *along its own angle*, so a slot beside or in front of the
    // leader would make its bot run ahead of the person it follows to hold the
    // place - overtaking her in a corridor. Behind-only keeps every bot trailing.
    constexpr float BOT_FOLLOW_ARC_SPAN = float(M_PI) / 2.0f;

    // How far a follower may sit off its own slot angle before it walks back, as
    // a fraction of the slot width. `MoveFollow`'s own tolerance is a quarter turn
    // (`ChaseAngle`'s default), which is wider than a slot in any party of three
    // or more: neighbouring followers accept each other's angles and come to rest
    // on the same point. A twentieth of a slot pins each follower to its own
    // angle - within 0.13 yd at the default distance in a four-follower party,
    // where the slot itself is 2.6 yd wide - so the middle of the arc does not
    // bunch up while the outside slots stay free to walk.
    constexpr float BOT_FOLLOW_SLOT_TOLERANCE = 0.05f;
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
    // How far above the bot an escape spot's floor is searched from (EscapeSpotUsable), at most.
    constexpr float BOT_HAZARD_SPOT_MAX_RISE_YD = 12.0f;
}

namespace BotAIDetail
{
    // An encounter boss whose script holds it where it stands (no combat movement, The Twin Fangs in the venom): it never
    // walks to its tank, so a tank that leaves its melee reach is out of reach until it walks back.
    bool HoldsItsGround(Creature* boss)
    {
        ScriptedAI const* const ai = boss && boss->IsAIEnabled() ? dynamic_cast<ScriptedAI const*>(boss->AI()) : nullptr;
        return ai && !ai->IsCombatMovementAllowed();
    }

    /// Whether a ranged or healer stand keeps the band round \a unit in a boss encounter: an encounter boss does (the band
    /// keeps them out of what strikes round it); an add of the encounter is dealt with from anywhere in casting reach, as
    /// players do, and a walk out to a band round it would cancel the casts at it.
    bool KeepsCombatBand(Unit const* unit)
    {
        Creature const* const creature = unit ? unit->ToCreature() : nullptr;
        if (!creature)
            return false;
        return creature->isWorldBoss() || BotDungeonDetail::IsEncounterBoss(creature);
    }

    /// The shared two-way eye-height sight test (`BotSteer::EyesMeetAt` / `BotSteer::EyesMeet`).
    bool BotEyesMeetAt(Map const* map, PhaseShift const& phase, float x, float y, float ez, float ux, float uy, float uz)
    {
        return BotSteer::EyesMeetAt(map, phase, x, y, ez, ux, uy, uz);
    }

    bool BotEyesMeet(Map const* map, PhaseShift const& phase, float x, float y, float ez, Unit const* unit)
    {
        return BotSteer::EyesMeet(map, phase, x, y, ez, unit);
    }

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
    /// The point a stand walk to (x, y, z) moves to: the spot, or the rim waypoint of the encounter's no-go detour. A
    /// waypoint within a yard of the bot is no walk (the move ends in the tick it starts, every tick): the walk goes to
    /// the spot itself.
    void StandWalkDest(Player* bot, float& x, float& y, float& z, bool hazards)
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

    // A summoner farther than this from its dealer is walked to first: a step out of a danger does not aim at it.
    constexpr float ORDERED_VICTIM_YD = 20.0f;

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
        // A dealer strikes what it passes while it steps out of a danger. The step's end is chosen for the summoner its order names.
        else if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI()))
            if (Creature* const summoner = ai->OrderedSummoner(); summoner && bot->GetExactDist2d(summoner) <= ORDERED_VICTIM_YD)
            {
                victim = summoner;
                hold.Ordered = true;
            }
        if (!victim || !victim->IsAlive() || victim->GetMap() != bot->GetMap()
            || !BotTurnMemo::MayAttack(bot, victim))
            return hold;
        // A victim under the ground (a boss that submerged) has no reach to keep: the escape goes where the ground is safe.
        if (victim->GetStandState() == UNIT_STAND_STATE_SUBMERGED)
            return hold;

        float const meleeBand = bot->GetMeleeRange(victim) + BOT_HAZARD_KEEP_VICTIM_TOLERANCE;
        hold.Has = true;
        hold.Victim = victim;
        bool const fightsInMelee = BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee;
        hold.InMelee = fightsInMelee && bot->IsWithinMeleeRange(victim);
        // Inside melee: the hold is the melee band and nothing wider. At range: the hold is the distance the
        // bot is already fighting at; a healer or caster beside its target keeps its casts farther out (`BotHazard::HoldYd`). Both are centre distances - what a spot is measured with (the melee band
        // is one already: `IsWithinMeleeRange` measures centres) - never `GetDistance`, which takes both combat
        // reaches off and so would hold a ranged bot ~3 yd closer than it stands.
        hold.Limit = BotHazard::HoldYd(fightsInMelee, hold.InMelee, bot->GetExactDist2d(victim), meleeBand);
        // The tank of a boss that holds its ground and swings at it: every spot stays in the boss's own reach, wherever
        // the tank stands now, since the boss swings its ranged attack at a tank out of it.
        if (Creature* const victimCreature = victim->ToCreature(); victimCreature && sBotLfgMgr->IsPartyTank(bot)
            && victimCreature->GetVictim() == bot && HoldsItsGround(victimCreature))
            hold.Limit = StillBossReach2d(bot, victimCreature, BOT_STILL_BOSS_REACH_MARGIN_YD);
        return hold;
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

    float RadialKnock::LevelYd() const
    {
        return std::min(60.0f, SpeedXY * 2.0f * SpeedZ / float(Movement::gravity));
    }

    RadialKnock RadialKnockOf(SpellInfo const* info)
    {
        RadialKnock knock;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect(SPELL_EFFECT_KNOCK_BACK) && !effect.IsEffect(SPELL_EFFECT_KNOCK_BACK_DEST))
                continue;
            Targets const a = effect.TargetA.GetTarget();
            if (!effect.IsTargetingArea() || (a != TARGET_DEST_CASTER && a != TARGET_SRC_CASTER && a != TARGET_UNIT_CASTER))
                continue;
            RadialKnock const one{ std::fabs(float(effect.MiscValue) * 0.1f), std::max(0.0f, float(effect.CalcValue()) * 0.1f) };
            if (one.LevelYd() > knock.LevelYd())
                knock = one;
        }
        return knock;
    }

    std::vector<RestingReach> RestingReaches(Player* bot, float carriedYd)
    {
        // The farthest throw from the bot's place plus the widest distance a creature notices it at.
        constexpr float SearchYd = 90.0f;
        // Creatures shift about their place, and a thrown member runs on a little.
        constexpr float MarginYd = 5.0f;
        auto check = [bot](Unit* unit)
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && !creature->IsInCombat() && !creature->HasReactState(REACT_PASSIVE)
                && creature->IsHostileTo(bot) && BotTurnMemo::MayAttack(bot, creature);
        };
        std::vector<Unit*> found;
        Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
        Cell::VisitAllObjects(bot->GetPositionX(), bot->GetPositionY(), bot->GetMap(), searcher, SearchYd);
        std::vector<RestingReach> resting;
        for (Unit* const unit : found)
            resting.push_back({ unit->GetPositionX(), unit->GetPositionY(), unit->GetPositionZ(),
                std::max(unit->ToCreature()->GetAttackDistance(bot), carriedYd > 0.0f ? carriedYd + unit->GetCombatReach() : 0.0f) + MarginYd });
        return resting;
    }

    Position ThrowLanding(Player* bot, RadialKnock const& knock, float fromX, float fromY, float x, float y)
    {
        float const angle = std::atan2(y - fromY, x - fromX);
        float const cosine = std::cos(angle), sine = std::sin(angle);
        float const spotZ = EncounterSpotFloor(bot, x, y);
        auto const surface = [&](float flown)
        {
            constexpr float AboveYd = 6.0f;
            constexpr float DeepestYd = 60.0f;
            return bot->GetMap()->GetHeight(bot->GetPhaseShift(), x + cosine * flown, y + sine * flown, spotZ + AboveYd, true, DeepestYd);
        };
        // The flight starts on the surface it is measured over: from a floor read lower, off a slope the bot does not stand on yet, it would end at its first yard.
        float const startZ = std::max(spotZ, surface(0.0f));
        float floorZ = startZ;
        float const yd = BotGroundWalk::FlightYd(knock.SpeedXY, knock.SpeedZ, float(Movement::gravity), [&](float flown)
        {
            float const z = surface(flown);
            // No floor there: the member stops at the edge of the world it knows.
            if (z <= INVALID_HEIGHT)
                return std::numeric_limits<float>::max();
            floorZ = z;
            return z - startZ;
        });
        return { x + cosine * yd, y + sine * yd, floorZ };
    }

    bool ThrownToResting(Player* bot, std::vector<RestingReach> const& resting, RadialKnock const& knock, float fromX, float fromY, float x, float y)
    {
        if (resting.empty() || knock.SpeedXY <= 0.0f || knock.SpeedZ <= 0.0f)
            return false;
        Position const land = ThrowLanding(bot, knock, fromX, fromY, x, y);
        return std::any_of(resting.begin(), resting.end(), [&](RestingReach const& one)
        {
            return std::hypot(one.X - land.GetPositionX(), one.Y - land.GetPositionY(), one.Z - land.GetPositionZ()) <= one.Radius;
        });
    }

    namespace
    {
        /// The two heights a spot's floor is searched at (`EscapeSpotUsable`); whether they differ.
        bool EscapeSpotFloors(Player* bot, float x, float y, float& z, float& highZ)
        {
            float const rise = std::min(std::hypot(x - bot->GetPositionX(), y - bot->GetPositionY()), BOT_HAZARD_SPOT_MAX_RISE_YD);
            highZ = bot->GetPositionZ() + rise;
            bot->UpdateAllowedPositionZ(x, y, highZ);
            z = bot->GetPositionZ();
            bot->UpdateAllowedPositionZ(x, y, z);
            return std::fabs(highZ - z) > 1.0f;
        }

        float EscapePathMaxYd(float straightYd)
        {
            return straightYd * BOT_HAZARD_SPOT_PATH_RATIO + BOT_HAZARD_SPOT_PATH_SLACK;
        }
    }

    bool EscapeGround::CutOff(float x, float y)
    {
        if (_bot->GetExactDist2d(x, y) > _farthestYd)
            return false;
        BotPerf::Scope const perfScope(BotPerf::Id::EscapeCutOff);
        if (!_path)
        {
            _path.emplace(_bot);
            _ground = _path->JoinedGroundWithin(EscapePathMaxYd(_farthestYd));
        }
        if (!_ground.Known)
            return false;
        float z = 0.0f, highZ = 0.0f;
        bool const twoFloors = EscapeSpotFloors(_bot, x, y, z, highZ);
        if (_path->MayBeJoined(_ground, x, y, z) || (twoFloors && _path->MayBeJoined(_ground, x, y, highZ)))
            return false;
        BotPerf::CountActed(BotPerf::Id::EscapeCutOff);
        return true;
    }

    /// The world's say on a geometry-safe spot: a walkable path of sane length, and for a
    /// bot fighting at range a line of sight to its victim from there. `z` receives the spot's floor. In a
    /// dungeon run, a spot inside an un-engaged hostile's aggro radius is no spot (`BotDungeonMgr::MemberMoveAllowed`,
    /// kind `hazard`): with the tank fighting the Shadowy Attendants at their spawn, its dodges out of a Haunted
    /// Servitor's ground effect and a Rain of Fire walked it 14-16 yd from Baron Silverlaine and pulled him.
    bool EscapeSpotUsable(Player* bot, VictimHold const& hold, float x, float y, float& z, SpotRejects* rejects,
        float* pathYd)
    {
        BotPerf::Scope const perfScope(BotPerf::Id::EscapeSpot);
        // The floor is searched downward from the bot's height (`Map::GetHeight` ignores terrain more than a couple of
        // yards above the start), so a spot up a slope resolves to whatever lies below the terrain there - a cave floor
        // 30 yd down beside the Grizzled Warbringer camp in the Den of Nalorakk - and its path is incomplete. A spot is
        // first asked at the floor found from as high as a walkable slope can rise over the straight distance; the floor
        // from the bot's own height is the fallback when that one has no complete path.
        float highZ = 0.0f;
        bool const twoFloors = EscapeSpotFloors(bot, x, y, z, highZ);
        float const straight = std::hypot(x - bot->GetPositionX(), y - bot->GetPositionY());
        float const maxPathYd = EscapePathMaxYd(straight);
        // Behind a wall or over a drop no path within the limit leads to the spot at either height, and the search for one is the
        // longest there is: the polygons round the bot answer it. The gate below is asked at one height, so both heights must
        // answer it the same.
        bool noWay = !PathGenerator(bot).MayReachWithin(x, y, z, maxPathYd)
            && (!twoFloors || !PathGenerator(bot).MayReachWithin(x, y, highZ, maxPathYd));
        if (noWay && twoFloors)
        {
            Creature* nearest = nullptr;
            float margin = 0.0f;
            noWay = sBotDungeonMgr->MemberSpotClear(bot, x, y, z, nearest, margin) == sBotDungeonMgr->MemberSpotClear(bot, x, y, highZ, nearest, margin);
        }

        PathGenerator high(bot);
        PathGenerator low(bot);
        PathGenerator* searched = nullptr;
        if (twoFloors && !noWay)
        {
            high.CalculatePath(x, y, highZ, false);
            if (!(high.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)))
            {
                z = highZ;
                searched = &high;
            }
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

        // The refusal line describes the first path that failed; the others are only counted.
        if (noWay && (!rejects || rejects->HasPath))
        {
            BotPerf::CountActed(BotPerf::Id::EscapeSpot);
            if (rejects)
                ++rejects->Path;
            return false;
        }

        if (!searched)
        {
            low.CalculatePath(x, y, z, false);
            searched = &low;
        }
        PathGenerator const& path = *searched;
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

        if (path.GetPathLength() > maxPathYd)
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

        // An escape does not lead through an announced strike that lands while the bot is in it or has just left it, its own one included.
        std::vector<std::pair<float, float>> way;
        for (G3D::Vector3 const& point : path.GetPath())
            way.emplace_back(point.x, point.y);
        if (BotHazard::PathMeetsStrike(bot, way, BotHazard::ESCAPE_LEAD_SEC))
        {
            if (rejects)
                ++rejects->Strike;
            return false;
        }

        if (BotFloor::StepRefused(bot, x, y, z))
        {
            if (rejects)
                ++rejects->Floor;
            return false;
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
    }          // yd

    float AngleOffDeg(float a, float b)
    {
        float d = std::fabs(Position::NormalizeOrientation(a - b));
        if (d > float(M_PI))
            d = 2.0f * float(M_PI) - d;
        return d * (180.0f / float(M_PI));
    }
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
            float const radius = hazard.Radius + bot->GetCombatReach() + hazard.SourceReach();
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
        BotEncounter::Policy const* policy, float x, float y, uint32 aheadMs, float margin)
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
            float const radius = hazard.Radius + bot->GetCombatReach() + hazard.SourceReach() + margin;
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

namespace BotThrowLanding
{
    namespace
    {
        constexpr uint32 HALO_HOLY = 120517, HALO_SHADOW = 120644, HALO_HOLY_RETURN = 449840, HALO_SHADOW_RETURN = 453094;
        constexpr uint32 SURGE_HOLY = 453112, SURGE_SHADOW = 453113, TALENT_POWER_SURGE = 453109, TALENT_DIVINE_HALO = 449806;
    }

    std::optional<Position> Ahead(Player* bot, uint32 withinMs)
    {
        Creature* boss = nullptr;
        BotEncounter::ActivePolicy(bot, &boss);
        Unit* const victim = bot->GetVictim();
        Creature* const target = victim ? victim->ToCreature() : nullptr;
        std::optional<Position> land;
        uint32 firstMs = withinMs;
        for (Creature* const caster : { boss, target != boss ? target : nullptr })
        {
            if (!caster || !caster->IsAlive() || !caster->IsInCombat())
                continue;
            for (BotTankAt::CastDue const& cast : BotTankOrders::CastsDue(caster))
            {
                if (cast.InMs > firstMs)
                    continue;
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(cast.Spell, bot->GetMap()->GetDifficultyID());
                BotAIDetail::RadialKnock const knock = info ? BotAIDetail::RadialKnockOf(info) : BotAIDetail::RadialKnock();
                if (knock.SpeedXY <= 0.0f || knock.SpeedZ <= 0.0f)
                    continue;
                firstMs = cast.InMs;
                land = BotAIDetail::ThrowLanding(bot, knock, caster->GetPositionX(), caster->GetPositionY(), bot->GetPositionX(), bot->GetPositionY());
            }
        }
        return land;
    }

    float RingYd(Player* bot)
    {
        if (bot->GetClass() != CLASS_PRIEST)
            return 0.0f;
        uint32 const halo = bot->HasSpell(HALO_SHADOW) ? HALO_SHADOW : bot->HasSpell(HALO_HOLY) ? HALO_HOLY : 0;
        SpellInfo const* const info = halo ? sSpellMgr->GetSpellInfo(halo, bot->GetMap()->GetDifficultyID()) : nullptr;
        if (!info)
            return 0.0f;
        constexpr Milliseconds ReadySoon = 10s;
        bool const runs = std::ranges::any_of(std::initializer_list<uint32>{ HALO_HOLY, HALO_SHADOW, HALO_HOLY_RETURN, HALO_SHADOW_RETURN, SURGE_HOLY, SURGE_SHADOW },
            [bot](uint32 aura) { return bot->HasAura(aura); });
        if (!runs && bot->GetSpellHistory()->GetRemainingCooldown(info) > ReadySoon)
            return 0.0f;
        bool centred = false;
        return BotDungeonMgr::EnemyAreaRadius(info, bot, centred);
    }

    uint32 RingsRunMs(Player const* bot)
    {
        // The cast and one ring's way out; its way back; the further rings Power Surge sends.
        constexpr uint32 RING_MS = 4000, BACK_MS = 2500, SURGE_MS = 10000;
        return RING_MS + (bot->HasAura(TALENT_DIVINE_HALO) ? BACK_MS : 0) + (bot->HasAura(TALENT_POWER_SURGE) ? SURGE_MS : 0);
    }
}
