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

#include "BotFloorOrders.h"
#include "BotAI.h"
#include "BotDungeonRun.h"
#include "BotFloor.h"
#include "BotFloorRules.h"
#include "BotDungeonMgr.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotNavLinks.h"
#include "BotPerf.h"
#include "BotSteer.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ModelIgnoreFlags.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "Player.h"
#include <cmath>

namespace
{
    using Run = BotInstanceController::Run;
    using Member = Run::FloorMember;

    constexpr uint32 SAMPLE_MS = 500;
    constexpr float SAMPLE_STAYS_YD = 0.5f;
    // A member put this far from its last sample (a teleport, a link) starts anew: its old floor point is not the way back.
    constexpr float SAMPLE_JUMP_YD = 40.0f;
    // The floor point a member goes back to lies at most this far.
    constexpr float FLOOR_REACH_YD = 60.0f;
    // A place beside the floor point lies at most this much higher or lower.
    constexpr float LAND_HEIGHT_YD = 3.0f;
    // A link's mouth this near is the way off.
    constexpr float LINK_NEAR_YD = 5.0f;
    // The jump: the height that clears a rim, the time it may take.
    constexpr float JUMP_RIM_YD = 2.0f;
    constexpr uint32 JUMP_START_MS = 300;
    constexpr uint32 JUMP_MAX_MS = 5000;

    BotEvent FloorRow(char const* type, Player const* bot, Run const& run, Member const& member)
    {
        BotEvent ev("Group", "floor", type);
        ev.Bot(bot).By("framework");
        GroupJoinKey(ev, run.Group, run.InstanceId);
        ev.Str("ground", member.OnMesh ? "closed_part" : "off_mesh").Real("to_x", member.X).Real("to_y", member.Y).Real("to_z", member.Z);
        return ev;
    }

    bool AtLink(Player const* bot)
    {
        for (BotNavLinks::Link const& link : *BotNavLinks::Of(bot->GetMapId()))
            if (bot->GetExactDist(link.Ax, link.Ay, link.Az) <= link.Radius + LINK_NEAR_YD
                || bot->GetExactDist(link.Bx, link.By, link.Bz) <= link.Radius + LINK_NEAR_YD)
                return true;
        return false;
    }

    /// The nearest other member on the open floor: where a member that never stood on it goes.
    bool FloorOfParty(Player* bot, Run const& run, Member& member)
    {
        Group const* const group = sGroupMgr->GetGroupByGUID(run.Group);
        if (!group)
            return false;
        float best = FLOOR_REACH_YD;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const other = reference.GetSource();
            if (!other || other == bot || !other->IsInMap(bot) || !other->IsAlive() || bot->GetExactDist(other) >= best
                || BotFloor::GroundAt(other, other->GetPositionX(), other->GetPositionY(), other->GetPositionZ()) != BotFloor::Ground::Open)
                continue;
            best = bot->GetExactDist(other);
            member.X = other->GetPositionX();
            member.Y = other->GetPositionY();
            member.Z = other->GetPositionZ();
            member.HasFloor = true;
        }
        return member.HasFloor;
    }

    /// Whether a member of the party fights an enemy on the ground \a bot stands on: the same closed part, or ground off the mesh
    /// near it. Any member's enemy counts, a healer has none of its own: a fight on a small platform is no stranding.
    bool PartyFightsHere(Player* bot, Run const& run, Member const& member)
    {
        Group const* const group = sGroupMgr->GetGroupByGUID(run.Group);
        if (!group)
            return false;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const other = reference.GetSource();
            Unit const* const victim = other && other->IsInMap(bot) && other->IsAlive() ? other->GetVictim() : nullptr;
            if (!victim || !victim->IsAlive() || bot->GetExactDist(victim) > FLOOR_REACH_YD)
                continue;
            float const x = victim->GetPositionX(), y = victim->GetPositionY(), z = victim->GetPositionZ();
            if (member.OnMesh ? BotFloor::SamePart(bot, member.SampleX, member.SampleY, member.SampleZ, x, y, z)
                : BotFloor::GroundAt(bot, x, y, z) == BotFloor::Ground::None)
                return true;
        }
        return false;
    }

    /// The areas about to strike a point near \a bot.
    std::vector<BotFloorRules::Strike> StrikesNear(Player* bot)
    {
        std::vector<BotFloorRules::Strike> strikes;
        if (!bot->IsInCombat())
            return strikes;
        int64 const now = int64(GameTime::GetGameTimeMS());
        for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE))
            if (BotHazard::StrikesPoint(hazard) && hazard.StrikesAtMs > now)
                strikes.push_back({ hazard.PointX, hazard.PointY, hazard.Radius + bot->GetCombatReach() });
        return strikes;
    }

    bool Teleport(Player* bot, Run const& run, Member& member, char const* why)
    {
        BotEvent row = FloorRow("leave", bot, run, member);
        row.Str("how", "teleport").Str("why", why).Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ());
        bool const ok = BotSteer::TeleportToSafeSpot(bot, WorldLocation(bot->GetMapId(), member.X, member.Y, member.Z, bot->GetOrientation()));
        row.Bool("done", ok).Emit();
        if (ok)
            BotSteer::Forget(bot->GetGUID());
        return ok;
    }
}

bool BotFloorOrders::Execute(Player* bot, Run& run, uint32 now)
{
    Member& member = run.Floor[bot->GetGUID()];
    if (member.JumpMs)
    {
        uint32 const jumpMs = getMSTimeDiff(member.JumpMs, now);
        if (jumpMs < JUMP_START_MS || (!bot->movespline->Finalized() && jumpMs < JUMP_MAX_MS))
        {
            if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
                ai->ClaimMove(MoveOwner::Run, "floor_leave", getMSTime() + JUMP_START_MS);
            return true;
        }
        member.JumpMs = 0;
        member.OffMs = 0;
        member.SampleMs = 0;
        BotSteer::Forget(bot->GetGUID());
        if (BotFloor::GroundAt(bot, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()) != BotFloor::Ground::Open)
            Teleport(bot, run, member, "jump_missed");
        else
            FloorRow("leave_landed", bot, run, member).UInt("ms", jumpMs).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY())
                .Real("z", bot->GetPositionZ()).Emit();
        return false;
    }
    if (member.SampleMs && getMSTimeDiff(member.SampleMs, now) < SAMPLE_MS)
        return false;
    BotPerf::Scope const scope(BotPerf::Id::FloorLeave);
    float const movedYd = bot->GetExactDist(member.SampleX, member.SampleY, member.SampleZ);
    // A member that stands where the floor was found open stands on it still.
    if (member.SampleMs && member.HasFloor && !member.OffMs && movedYd < SAMPLE_STAYS_YD)
    {
        member.SampleMs = now ? now : 1;
        return false;
    }
    if (member.SampleMs && movedYd > SAMPLE_JUMP_YD)
        member.HasFloor = false;
    member.SampleMs = now ? now : 1;
    member.SampleX = bot->GetPositionX();
    member.SampleY = bot->GetPositionY();
    member.SampleZ = bot->GetPositionZ();
    if (bot->GetTransport() || bot->GetVehicle() || bot->IsFlying() || bot->IsInWater() || bot->IsFalling()
        || bot->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_JUMPING | UNIT_STATE_CHARGING))
    {
        member.OffMs = 0;
        return false;
    }

    BotFloor::Ground const ground = BotFloor::GroundAt(bot, member.SampleX, member.SampleY, member.SampleZ);
    if (ground == BotFloor::Ground::Open)
    {
        if (member.OffMs && getMSTimeDiff(member.OffMs, now) >= BotFloorRules::LEAVE_CLOSED_MS)
            FloorRow("back", bot, run, member).UInt("ms", getMSTimeDiff(member.OffMs, now)).Emit();
        member.OffMs = 0;
        member.HasFloor = true;
        member.X = member.SampleX;
        member.Y = member.SampleY;
        member.Z = member.SampleZ;
        return false;
    }
    if (!member.OffMs)
        member.OffMs = now ? now : 1;
    member.OnMesh = ground == BotFloor::Ground::Closed;

    BotFloorRules::Stranded at;
    at.OnMesh = member.OnMesh;
    at.SinceMs = getMSTimeDiff(member.OffMs, now);
    std::vector<BotFloorRules::Strike> const strikes = StrikesNear(bot);
    at.StrikeDue = BotFloorRules::Struck(strikes, member.SampleX, member.SampleY);
    if (at.SinceMs < BotFloorRules::LEAVE_CLOSED_MS && !at.StrikeDue)
        return false;
    if (member.HasFloor && bot->GetExactDist(member.X, member.Y, member.Z) > FLOOR_REACH_YD)
        member.HasFloor = false;
    at.HasFloor = member.HasFloor || FloorOfParty(bot, run, member);
    // It is not put into an area about to strike: beside it, or it waits for the strike.
    if (at.HasFloor)
    {
        float const floorX = member.X, floorY = member.Y, floorZ = member.Z;
        float z = floorZ;
        float landX = floorX, landY = floorY;
        if (!BotFloorRules::LandingClear(strikes, landX, landY, [&](float x, float y)
            {
                Creature* nearest = nullptr;
                float margin = 0.0f;
                z = floorZ;
                bot->UpdateAllowedPositionZ(x, y, z);
                return std::fabs(z - floorZ) <= LAND_HEIGHT_YD && BotFloor::GroundAt(bot, x, y, z) == BotFloor::Ground::Open
                    && BotFloor::SamePart(bot, floorX, floorY, floorZ, x, y, z) && sBotDungeonMgr->MemberSpotClear(bot, x, y, z, nearest, margin);
            }))
            return false;
        member.X = landX;
        member.Y = landY;
        member.Z = z;
    }
    at.AtLink = AtLink(bot);
    at.FightsHere = PartyFightsHere(bot, run, member);
    at.RunYd = bot->GetExactDist2d(member.X, member.Y);
    at.DropYd = member.SampleZ - member.Z;
    float const eye = std::max(member.SampleZ, member.Z) + JUMP_RIM_YD + 1.0f;
    at.Clear = bot->GetMap()->isInLineOfSight(bot->GetPhaseShift(), member.SampleX, member.SampleY, eye, member.X, member.Y, eye,
            LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)
        && bot->GetMap()->isInLineOfSight(bot->GetPhaseShift(), member.X, member.Y, eye, member.X, member.Y, member.Z + 1.0f,
            LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
    switch (BotFloorRules::LeaveHow(at, bot->GetSpeed(MOVE_RUN)))
    {
        case BotFloorRules::Leave::Stay:
            return false;
        case BotFloorRules::Leave::Teleport:
            if (Teleport(bot, run, member, at.Clear ? "too_far" : "blocked"))
                member.OffMs = 0;
            return false;
        case BotFloorRules::Leave::Jump:
            break;
    }
    if (!BotAI::MayMoveBot(bot, MoveOwner::Run, "floor_leave"))
        return false;
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
        ai->ClaimMove(MoveOwner::Run, "floor_leave", getMSTime() + JUMP_START_MS);
    bot->InterruptNonMeleeSpells(false);
    bot->GetMotionMaster()->MoveJump(EVENT_JUMP, Position(member.X, member.Y, member.Z, bot->GetOrientation()), BotFloorRules::JUMP_SPEED, JUMP_RIM_YD);
    member.JumpMs = now ? now : 1;
    FloorRow("leave", bot, run, member).Str("how", "jump").UInt("off_ms", at.SinceMs).Real("run_yd", at.RunYd).Real("drop_yd", at.DropYd)
        .Real("from_x", member.SampleX).Real("from_y", member.SampleY).Real("from_z", member.SampleZ).Emit();
    return true;
}
