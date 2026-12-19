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

#include "BotDungeonMgrInternal.h"

namespace
{
    constexpr uint32 SHELTER_EVAL_MS = 1000;        // the tank's lead and leave gate are re-measured this often
    constexpr uint32 SHELTER_SLACK_MS = 3000;       // a walk into a shelter must end this long before the hazard
    constexpr uint32 SHELTER_MIN_LEAD_MS = 6000;    // the seek starts at least this long before the hazard
    constexpr uint32 SHELTER_RELOG_MS = 5000;       // a held leave decision is written again after this
    constexpr float SHELTER_SEARCH_YD = 120.0f;     // shelters farther than this in a straight line are not path-tested
    constexpr float SHELTER_STACK_YD = 2.5f;        // a non-tank member stands this far from the tank's spot at the centre
    constexpr float SHELTER_INSIDE_MARGIN_YD = 1.0f; // a member this far inside the rim has arrived

    char const* ShelterPhaseName(BotShelterState::Phase phase)
    {
        switch (phase)
        {
            case BotShelterState::Phase::Warning: return "warning";
            case BotShelterState::Phase::Wind: return "wind";
            default: return "calm";
        }
    }

    /// Whether (x, y) lies inside \a e shrunk by \a marginYd on each radius (a negative margin grows it).
    bool InShelterEllipse(BotShelterEllipse const& e, float x, float y, float marginYd)
    {
        float const rx = std::max(0.5f, e.RadiusX - marginYd);
        float const ry = std::max(0.5f, e.RadiusY - marginYd);
        float const dx = (x - e.X) / rx;
        float const dy = (y - e.Y) / ry;
        return dx * dx + dy * dy <= 1.0f;
    }

    int32 ShelterAt(BotShelterState const& state, float x, float y, float marginYd)
    {
        for (size_t i = 0; i < state.shelters.size(); ++i)
            if (InShelterEllipse(state.shelters[i], x, y, marginYd))
                return int32(i);
        return -1;
    }

    /// The instance's shelter state for \a bot's map, false when it reports none.
    bool ReadShelterState(Player* bot, BotShelterState& out)
    {
        InstanceScript* const script = bot ? bot->GetInstanceScript() : nullptr;
        return script && script->GetBotShelterState(out) && !out.shelters.empty();
    }

    /// The ground under (x, y), searched down from above \a refZ; \a refZ when there is none.
    float ShelterGroundZ(Player* bot, float x, float y, float refZ)
    {
        float const z = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, refZ + 20.0f, true, 60.0f);
        return z > INVALID_HEIGHT ? z : refZ;
    }

    /// The walked length of \a bot's navmesh path to (x, y, z); false when the path does not get there.
    bool ShelterPathYd(Player* bot, float x, float y, float z, float& outYd, float* outEndZ = nullptr)
    {
        PathGenerator path(bot);
        if (!path.CalculatePath(x, y, z, false))
            return false;
        if (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_BLANK))
            return false;
        Movement::PointsArray const& points = path.GetPath();
        float yd = 0.0f;
        for (size_t i = 1; i < points.size(); ++i)
            yd += (points[i] - points[i - 1]).length();
        outYd = yd;
        if (outEndZ && !points.empty())
            *outEndZ = points.back().z;
        return true;
    }

    /// The walk time over \a yd at the bot's run speed, at least the base run speed: a snare of the moment does not
    /// stretch the estimate (the party lead would otherwise cover the whole calm).
    uint32 ShelterWalkMs(Player* bot, float yd)
    {
        float const speed = std::max(baseMoveSpeed[MOVE_RUN], bot->GetSpeed(MOVE_RUN));
        return uint32(yd / speed * 1000.0f);
    }

    /// The nearest shelter of \a state to \a bot by path among those \a accept takes; -1 when none is reachable.
    template <typename Accept>
    int32 NearestShelterByPath(Player* bot, BotShelterState const& state, Accept accept, float& outYd)
    {
        int32 best = -1;
        outYd = 0.0f;
        for (size_t i = 0; i < state.shelters.size(); ++i)
        {
            BotShelterEllipse const& e = state.shelters[i];
            if (!accept(e))
                continue;
            if (bot->GetExactDist2d(e.X, e.Y) > SHELTER_SEARCH_YD)
                continue;
            float const z = ShelterGroundZ(bot, e.X, e.Y, bot->GetPositionZ());
            float yd = 0.0f;
            if (!ShelterPathYd(bot, e.X, e.Y, z, yd))
                continue;
            if (best < 0 || yd < outYd)
            {
                best = int32(i);
                outYd = yd;
            }
        }
        return best;
    }

    /// \a member's slot in its group (0..), for the spread of the spots round a shelter's centre.
    uint32 ShelterSlot(Player* member)
    {
        uint32 slot = 0;
        if (Group* const group = member->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                if (reference.GetSource() == member)
                    return slot;
                ++slot;
            }
        return slot;
    }
}


bool BotDungeonMgr::ShelterSeeking(Player* bot, Run const& run) const
{
    if (!run.Shelter.ShelterActive || !run.Shelter.ShelterSeek)
        return false;
    BotShelterState state;
    return ReadShelterState(bot, state) && bot->GetAreaId() == state.areaId;
}

bool BotDungeonMgr::ShelterOwnsMovement(Player* bot) const
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return false;
    if (!entry || entry->Wipe || entry->Ending || entry->MapId != bot->GetMapId())
        return false;
    if (entry->Shelter.ShelterActive && entry->Shelter.ShelterSeek)
    {
        auto const it = entry->Shelter.ShelterMembers.find(bot->GetGUID());
        // A member with no reachable shelter keeps following the tank.
        if (it != entry->Shelter.ShelterMembers.end() && it->second.Index == -2)
            return false;
    }
    return ShelterSeeking(bot, *entry);
}

bool BotDungeonMgr::ShelterTankSpot(Player* tank, Run const& run, float& x, float& y, float& z) const
{
    if (!ShelterSeeking(tank, run))
        return false;
    auto const it = run.Shelter.ShelterMembers.find(tank->GetGUID());
    if (it == run.Shelter.ShelterMembers.end() || it->second.Index < 0)
        return false;
    x = it->second.X;
    y = it->second.Y;
    z = it->second.Z;
    return true;
}

bool BotDungeonMgr::ShelterSpot(Player* member, Unit* target, float& x, float& y, float& z)
{
    if (!member || !member->IsAlive())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    if (!entry.Member())
        return false;
    if (!entry)
        return false;
    Run& run = *entry;
    if (run.Wipe || run.Ending || run.MapId != member->GetMapId() || run.Tank == member->GetGUID())
        return false;
    if (!ShelterSeeking(member, run))
        return false;

    auto const it = run.Shelter.ShelterMembers.find(member->GetGUID());
    if (it == run.Shelter.ShelterMembers.end() || it->second.Index < 0)
        return false;

    // A melee member fights a target that stands at least its melee range inside the shelter's rim, so the chase keeps
    // it inside (the tank holds the pack there); a target nearer the rim or outside it is left until the hazard has
    // passed and the member holds its spot.
    if (target && BotAI::ResolveCombatPosture(member) == BotAI::CombatPosture::Melee)
    {
        BotShelterState state;
        if (ReadShelterState(member, state) && size_t(it->second.Index) < state.shelters.size()
            && InShelterEllipse(state.shelters[it->second.Index], target->GetPositionX(), target->GetPositionY(),
                member->GetMeleeRange(target)))
            return false;
    }

    x = it->second.X;
    y = it->second.Y;
    z = it->second.Z;
    return true;
}

bool BotDungeonMgr::UpdateShelter(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    BotShelterState state;
    bool const active = bot->GetMapId() == run.MapId && !run.Wipe && ReadShelterState(bot, state);
    bool const isTank = run.Tank == bot->GetGUID();

    if (!active)
    {
        // The hazard's cycle is over (or it has not started): only the member that sees the instance's answer ends
        // the phase, so a member on another map does not end it for the party.
        if (run.Shelter.ShelterActive && bot->GetMapId() == run.MapId && !run.Wipe)
        {
            BotEvent ev("Dungeon", "shelter", "phase");
            ev.Bot(bot).By("bot");
            GroupJoinKey(ev, run.Group, run.InstanceId);
            ev.Str("result", "off").UInt("cycle", run.Shelter.ShelterSeekCycle).Emit();
            run.Shelter.ShelterActive = false;
            run.Shelter.ShelterSeek = false;
            run.Shelter.ShelterMembers.clear();
            run.Shelter.ShelterLastPhase = 0xFF;
        }
        return false;
    }

    run.Shelter.ShelterActive = true;
    bool const inArea = bot->GetAreaId() == state.areaId;

    // The tank's lead: how long before the hazard the party starts for its shelter, from the tank's walk to the
    // nearest one, re-measured in the calm.
    if (isTank && inArea && state.phase == BotShelterState::Phase::Calm && !run.Shelter.ShelterSeek
        && (!run.Shelter.ShelterLeadEvalMs || getMSTimeDiff(run.Shelter.ShelterLeadEvalMs, now) >= SHELTER_EVAL_MS))
    {
        run.Shelter.ShelterLeadEvalMs = now ? now : 1;
        uint32 lead = SHELTER_MIN_LEAD_MS;
        if (ShelterAt(state, bot->GetPositionX(), bot->GetPositionY(), SHELTER_INSIDE_MARGIN_YD) < 0)
        {
            float yd = 0.0f;
            if (NearestShelterByPath(bot, state, [](BotShelterEllipse const&) { return true; }, yd) >= 0)
                lead = std::max(lead, ShelterWalkMs(bot, yd) + SHELTER_SLACK_MS);
        }
        run.Shelter.ShelterLeadMs = lead;
    }

    uint32 const lead = std::max(run.Shelter.ShelterLeadMs, SHELTER_MIN_LEAD_MS);
    bool const seek = state.phase != BotShelterState::Phase::Calm || state.msUntilWind <= lead;

    auto const Row = [&](char const* type)
    {
        BotEvent ev("Dungeon", "shelter", type);
        ev.Bot(bot).By("bot");
        GroupJoinKey(ev, run.Group, run.InstanceId);
        ev.UInt("cycle", state.cycle).Str("phase", ShelterPhaseName(state.phase)).UInt("ms_until_wind", state.msUntilWind)
            .UInt("ms_until_calm", state.msUntilCalm);
        return ev;
    };

    // The run's phase: the seek starts for a cycle once and ends when that cycle's hazard has passed.
    if (seek && (!run.Shelter.ShelterSeek || run.Shelter.ShelterSeekCycle != state.cycle))
    {
        run.Shelter.ShelterSeek = true;
        run.Shelter.ShelterSeekCycle = state.cycle;
        run.Shelter.ShelterSeekSinceMs = now ? now : 1;
        run.Shelter.ShelterMembers.clear();
        Row("phase").Str("result", "seek").UInt("lead_ms", lead).Emit();
    }
    else if (!seek && run.Shelter.ShelterSeek)
    {
        run.Shelter.ShelterSeek = false;
        run.Shelter.ShelterMembers.clear();
        run.Shelter.ShelterGateEvalMs = 0;
        Row("phase").Str("result", "calm").UInt("seek_ms", getMSTimeDiff(run.Shelter.ShelterSeekSinceMs, now)).Emit();
    }
    if (run.Shelter.ShelterLastPhase != uint32(state.phase))
    {
        run.Shelter.ShelterLastPhase = uint32(state.phase);
        if (state.phase == BotShelterState::Phase::Warning && !run.Shelter.ShelterSeek)
            Row("phase").Str("result", "warning_unseen").Emit();
    }

    if (!run.Shelter.ShelterSeek || !bot->IsAlive())
        return false;

    // A member outside the hazard's area is not moved by the shelter phase and follows as usual.
    if (!inArea)
        return false;

    // This member's shelter for the seek: the one it stands on, else the tank's when the member gets there before the
    // hazard, else its own nearest by path.
    Run::ShelterState::ShelterMember& member = run.Shelter.ShelterMembers[bot->GetGUID()];
    if (member.Index == -1)
    {
        member.PickedMs = now ? now : 1;
        int32 index = ShelterAt(state, bot->GetPositionX(), bot->GetPositionY(), SHELTER_INSIDE_MARGIN_YD);
        float yd = 0.0f;
        member.Via = "inside";
        if (index < 0 && !isTank)
        {
            auto const tankIt = run.Shelter.ShelterMembers.find(run.Tank);
            if (tankIt != run.Shelter.ShelterMembers.end() && tankIt->second.Index >= 0)
            {
                BotShelterEllipse const& e = state.shelters[tankIt->second.Index];
                float const z = ShelterGroundZ(bot, e.X, e.Y, bot->GetPositionZ());
                if (ShelterPathYd(bot, e.X, e.Y, z, yd) && ShelterWalkMs(bot, yd) <= state.msUntilWind + 1000)
                {
                    index = tankIt->second.Index;
                    member.Via = "tank";
                }
            }
        }
        if (index < 0)
        {
            index = NearestShelterByPath(bot, state, [](BotShelterEllipse const&) { return true; }, yd);
            member.Via = "own";
        }

        if (index < 0)
        {
            member.Index = -2;
            Row("target").Str("result", "none").Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Emit();
        }
        else
        {
            BotShelterEllipse const& e = state.shelters[index];
            float spotX = e.X;
            float spotY = e.Y;
            if (!isTank)
            {
                // The party stacks on the tank at the shelter's centre: the pack, the tank and every member (and any
                // Glacial Tomb summoned on one) stand inside one area spell's radius.
                float const angle = float(ShelterSlot(bot)) * float(2.0 * M_PI / 5.0);
                float const stack = std::min(SHELTER_STACK_YD, 0.5f * std::min(e.RadiusX, e.RadiusY));
                spotX += stack * std::cos(angle);
                spotY += stack * std::sin(angle);
            }
            float spotZ = ShelterGroundZ(bot, spotX, spotY, bot->GetPositionZ());
            float spotYd = 0.0f;
            if (!ShelterPathYd(bot, spotX, spotY, spotZ, spotYd, &spotZ))
            {
                spotX = e.X;
                spotY = e.Y;
                spotZ = ShelterGroundZ(bot, spotX, spotY, bot->GetPositionZ());
                ShelterPathYd(bot, spotX, spotY, spotZ, spotYd, &spotZ);
            }
            member.Index = index;
            member.Order = e.Order;
            member.X = spotX;
            member.Y = spotY;
            member.Z = spotZ;
            member.PathYd = yd;
            member.EtaMs = ShelterWalkMs(bot, yd);
            Row("target").Str("result", "picked").Str("via", member.Via).Int("index", index).UInt("order", e.Order)
                .Real("path_yd", yd).UInt("eta_ms", member.EtaMs).Bool("in_time", member.EtaMs <= state.msUntilWind)
                .Real("spot_x", spotX).Real("spot_y", spotY).Real("spot_z", spotZ).Bool("tank", isTank)
                .Bool("in_combat", bot->IsInCombat()).Emit();
        }
    }

    int32 const standing = ShelterAt(state, bot->GetPositionX(), bot->GetPositionY(), 0.0f);
    bool const fighting = bot->GetVictim() != nullptr;

    // The member's state as the hazard starts, once per seek: sheltered, or where it stands and why it is not.
    if (state.phase == BotShelterState::Phase::Wind && !member.HoldLogged)
    {
        member.HoldLogged = true;
        BotEvent row = Row("hold");
        row.Bool("sheltered", standing >= 0).Int("standing", standing).Int("index", member.Index).UInt("order", member.Order)
            .Bool("tank", isTank).Bool("fighting", fighting).Bool("hazard_escape", movementOverridden)
            .Str("victim", fighting ? bot->GetVictim()->GetName() : std::string());
        if (standing < 0)
        {
            float nearestYd = 0.0f;
            int32 nearest = -1;
            for (size_t i = 0; i < state.shelters.size(); ++i)
            {
                float const d = bot->GetExactDist2d(state.shelters[i].X, state.shelters[i].Y);
                if (nearest < 0 || d < nearestYd)
                {
                    nearest = int32(i);
                    nearestYd = d;
                }
            }
            char const* why = member.Index < 0 ? "no_shelter"
                : movementOverridden ? "hazard_escape"
                : fighting ? "fighting"
                : member.EtaMs > getMSTimeDiff(member.PickedMs, now) ? "too_far"
                : "not_arrived";
            row.Str("why", why).Int("nearest", nearest).Real("nearest_centre_yd", nearestYd)
                .Real("spot_yd", member.Index >= 0 ? bot->GetExactDist2d(member.X, member.Y) : -1.0f)
                .UInt("eta_ms", member.EtaMs).UInt("seek_ms", getMSTimeDiff(run.Shelter.ShelterSeekSinceMs, now))
                .UInt("picked_ms_ago", getMSTimeDiff(member.PickedMs, now));
        }
        row.Emit();
    }

    if (member.Index < 0)
        return false;

    BotShelterEllipse const& target = state.shelters[member.Index];
    bool const inside = InShelterEllipse(target, bot->GetPositionX(), bot->GetPositionY(), SHELTER_INSIDE_MARGIN_YD);
    if (inside && !member.Arrived)
    {
        member.Arrived = true;
        Row("arrive").Int("index", member.Index).UInt("order", member.Order).UInt("walk_ms", getMSTimeDiff(member.PickedMs, now))
            .UInt("eta_ms", member.EtaMs).Bool("tank", isTank).Bool("fighting", fighting).Emit();
    }

    // The tank's fight, and a melee member's on a target inside the shelter, are moved by the posture (`TankHoldsSpot`,
    // the melee chase); every other member walks to its spot whether or not it holds a target (an assist held back
    // for threat keeps the victim and runs no posture). A hazard escape outranks the shelter.
    if (movementOverridden)
        return false;
    if (fighting)
    {
        float sx = 0.0f, sy = 0.0f, sz = 0.0f;
        if (isTank || !ShelterSpot(bot, bot->GetVictim(), sx, sy, sz))
            return false;
    }

    MotionMaster* const motion = bot->GetMotionMaster();
    if (inside && bot->GetExactDist2d(member.X, member.Y) <= 2.0f)
    {
        MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE || active == CHASE_MOTION_TYPE)
        {
            motion->MoveIdle();
            bot->StopMoving();
        }
        return true;
    }

    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_shelter"))
        BotSteer::MoveTo(bot, member.X, member.Y, member.Z, "dungeon_shelter");
    return true;
}

bool BotDungeonMgr::ShelterLeaveHolds(Player* bot, Run& run, uint32 now, Unit* pullTarget)
{
    BotShelterState state;
    if (!ReadShelterState(bot, state) || bot->GetAreaId() != state.areaId)
        return false;
    if (run.Shelter.ShelterSeek)
        return true;

    int32 const current = ShelterAt(state, bot->GetPositionX(), bot->GetPositionY(), 0.0f);
    if (current < 0)
    {
        run.Shelter.ShelterGateLogged = -1;
        return false;
    }

    bool const pull = pullTarget != nullptr;
    ObjectGuid const targetGuid = pull ? pullTarget->GetGUID() : ObjectGuid::Empty;
    if (run.Shelter.ShelterGateEvalMs && getMSTimeDiff(run.Shelter.ShelterGateEvalMs, now) < SHELTER_EVAL_MS
        && run.Shelter.ShelterGatePull == pull && run.Shelter.ShelterGateTarget == targetGuid)
        return run.Shelter.ShelterGateHold;

    run.Shelter.ShelterGateEvalMs = now ? now : 1;
    run.Shelter.ShelterGatePull = pull;
    run.Shelter.ShelterGateTarget = targetGuid;

    uint32 const calmMs = state.periodMs > state.windMs + SHELTER_SLACK_MS ? state.periodMs - state.windMs - SHELTER_SLACK_MS : 0;
    uint32 const fromOrder = state.shelters[current].Order;
    float yd = 0.0f;
    int32 to = current;
    uint32 neededMs = 0;
    bool known = true;
    if (pull)
    {
        // The pull's fight is held on the tank's spot, which is this shelter: the time out of it is the walk to the
        // pack and back.
        known = ShelterPathYd(bot, pullTarget->GetPositionX(), pullTarget->GetPositionY(), pullTarget->GetPositionZ(), yd);
        neededMs = 2 * ShelterWalkMs(bot, yd) + SHELTER_SLACK_MS;
    }
    else
    {
        to = NearestShelterByPath(bot, state, [fromOrder](BotShelterEllipse const& e) { return e.Order > fromOrder; }, yd);
        known = to >= 0;
        neededMs = ShelterWalkMs(bot, yd) + SHELTER_SLACK_MS;
    }

    bool hold = false;
    char const* why = "in_time";
    if (!known)
        why = pull ? "no_path" : "none_ahead";
    else if (neededMs > calmMs)
    {
        // A leg no calm can hold starts in the first half of the calm.
        hold = state.msUntilWind < calmMs / 2;
        why = "longer_than_calm";
    }
    else if (neededMs > state.msUntilWind)
    {
        hold = true;
        why = "wind_first";
    }

    if (run.Shelter.ShelterGateLogged != int32(hold) || (hold && getMSTimeDiff(run.Shelter.ShelterGateLogMs, now) >= SHELTER_RELOG_MS))
    {
        BotEvent ev("Dungeon", "shelter", "leave");
        ev.Bot(bot).By("bot");
        GroupJoinKey(ev, run.Group, run.InstanceId);
        ev.UInt("cycle", state.cycle).Str("phase", ShelterPhaseName(state.phase)).UInt("ms_until_wind", state.msUntilWind)
            .Str("result", hold ? "hold" : "leave").Str("kind", pull ? "pull" : "walk").Str("why", why)
            .Int("from", current).UInt("from_order", fromOrder).Int("to", to)
            .UInt("to_order", to >= 0 ? state.shelters[to].Order : 0).Real("path_yd", yd).UInt("needed_ms", neededMs)
            .UInt("calm_ms", calmMs);
        if (pull)
            ev.UInt("entry", pullTarget->GetEntry()).Str("name", pullTarget->GetName());
        ev.Emit();
        run.Shelter.ShelterGateLogMs = now ? now : 1;
        run.Shelter.ShelterGateLogged = int32(hold);
    }

    run.Shelter.ShelterGateHold = hold;
    return hold;
}
