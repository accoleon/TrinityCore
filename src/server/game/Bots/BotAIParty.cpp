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
#include "BotConfig.h"
#include "BotEncounter.h"
#include "BotHoldOrders.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotPullChainOrders.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotTurnMemo.h"
#include "BotBoonOrders.h"
#include "BotBossFloorOrders.h"
#include "BotCrossOrders.h"
#include "BotFloor.h"
#include "BotGateOrders.h"
#include "BotPassageOrders.h"
#include "BotPrepOrders.h"
#include "BotPullApproachOrders.h"
#include "BotRecoveryOrders.h"
#include "BotWayOrders.h"

namespace
{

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
    // `BotCrossOrders::TryCross` does the rest.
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

    // In a dungeon or raid, the farthest a party member may stand from the bot and still anchor the assist leash.
    // A member that released and walks back from the instance entrance is hundreds of yards from the fight: an
    // enemy it pulls there is that member's fight, not one the bot leaves its own fight (a boss) to chase.
    constexpr float BOT_ASSIST_INSTANCE_MEMBER_SPAN = 100.0f;
    /// A step-aside point is on the navmesh when a polygon lies this close in 2D and in z.
    constexpr float BOT_SPACING_MESH_2D_YD = 0.5f;
    constexpr float BOT_SPACING_MESH_Z_YD = 1.5f;

    /// Whether \a bot holds no real specialization yet: the `Initial` pseudo-spec
    /// every class holds below level 10 (or none at all).
    bool HoldsInitialSpecialization(Player const* bot)
    {
        ChrSpecializationEntry const* const spec = sChrSpecializationStore.LookupEntry(uint32(bot->GetPrimarySpecialization()));
        return !spec || spec->OrderIndex >= INITIAL_SPECIALIZATION_INDEX;
    }

    /// Whether an order of its own holds \a bot: the party's boon, a dungeon gate's spawn, a held creature or the walk past creatures
    /// the party does not fight.
    bool ErrandHolds(Player const* bot)
    {
        return BotBoonOrders::HoldsBot(bot) || BotGateOrders::HoldsBot(bot) || BotHoldOrders::HoldsBot(bot) || BotPassageOrders::HoldsBot(bot);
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

    // A member its hazard escape holds is not stepped aside, and the chained pull below is not asked: its answer walks the
    // member to the wait point, which may lie inside the area the escape left.
    if (_hazardAvoidActive || StrikeHolds())
        return;

    // The run's first gather owns this member's movement (a
    // placer casting its Refreshment Table / Soulwell, a member walking to take
    // from one) - a step-aside would interrupt the cast or the walk.
    if (BotPrepOrders::OwnsMovement(me))
        return;

    // A member walking to or standing on its pre-pull spot is not stepped aside.
    if (BotPrepOrders::PrePullOwnsMovement(me))
        return;

    // A member holding its shelter from an instance hazard is not stepped aside out of it.
    if (BotShelterOrders::OwnsMovement(me))
        return;

    // A member beside the caster it brings into the stack, or on its walk to its ordered target, is not stepped aside from it.
    if (EscortsCaster(_targetOrder.Target) || _strikeWalking)
        return;

    // A member on an errand keeps its walk: the chained pull below would send it back to the wait point, once it is in combat on the
    // last yards to a gate's spawn.
    if (ErrandHolds(me))
        return;

    // A member on its way to the recovery's point, or holding there, keeps it: the chained pull below would send it back to
    // its wait point, and the party would never stand together.
    if (BotRecoveryOrders::Owns(me))
        return;

    // A member waiting at a chained pull's stop point is not stepped aside from it.
    if (BotPullChainOrders::OwnsMovement(me))
        return;

    // `quiet`: the framework's Bot.* keys are documented in `configs/bots.d/bots.conf`, a root-repo
    // file a slice must not write; reading quietly keeps the worldserver from flooding
    // "Missing name" until the canonical config carries the key.
    if (!sBotConfig->Spacing.Unstack)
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
    // A passenger does not step: a move issued to a seated bot moves it off its seat.
    if (me->GetVictim() || me->GetVehicle() || me->HasUnitState(UNIT_STATE_CASTING))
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
            if (onFloor && BotFloor::StepRefused(me, x, y, z))
            {
                onFloor = false;
                offMesh = true;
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

    // The human leash's *suspension* of this layer. `BotPrepOrders`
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
    // which only exists while the party's run is driven (`BotInstanceController::IsDrivingRun`).
    if (BotPrepOrders::HumanLeashHolds(me))
        return nullptr;

    // The run's puller walks the guide and follows nobody, whoever leads the
    // group: a real player in the run follows the puller (the human leash
    // measures the player from it), so a puller that walks back onto that player
    // between its guide moves undoes every walk while the player follows it, and
    // the run stands still.
    if (BotInstanceController::IsMarchAnchor(me))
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
    // the puller (`BotPullerOrders`) moves it out of.
    if (BotInstanceController::IsDrivingRun(me))
        return BotInstanceController::GetMarchAnchor(me);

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
    NoteRootAndStrikes();
    AckPositionOrders();
    AckTankOrders();
    // A member gathering into another's stack is placed as a soaker is.
    bool const soaking = UpdateEncounterSoak();
    bool const stacking = !soaking && UpdateEncounterStack();
    if (mechanic(MoveOwner::Soak, stacking ? "UpdateEncounterStack" : "UpdateEncounterSoak", soaking || stacking))
    {
        // Its place is taken, its attack is not: it strikes what it reaches from there.
        StrikeFromHeldSpot(anchor);
        return;
    }

    if (mechanic(MoveOwner::Intercept, "UpdateEncounterIntercept", UpdateEncounterIntercept()))
        return;

    if (mechanic(MoveOwner::Arena, "UpdateEncounterArena", UpdateEncounterArena()))
        return;

    SampleEncounterStand();
    // The target of an encounter's walk-out cast leaves the raid before any other layer moves it.
    if (mechanic(MoveOwner::WalkOut, "UpdateEncounterWalkOut", UpdateEncounterWalkOut()))
        return;

    // A member behind an encounter's cover holds there for the cast it covers from; the hazard escape and the chases
    // wait until it ends.
    if (mechanic(MoveOwner::Cover, "UpdateEncounterCover", UpdateEncounterCover()))
        return;

    // A damage dealer whose feet a layer leads strikes what it passes; the tank keeps what it holds and the healer heals.
    auto const strikePassing = [&]
    {
        if (!sBotLfgMgr->IsPartyTank(me) && !sBotRotationMgr->IsPartyHealer(me) && !BotRecoveryOrders::Owns(me))
            StrikeFromHeldSpot(anchor, true);
    };

    // The healer and a member that dies unless dispelled come to one side of an aura that bars targeting: the place such an aura's
    // bearer keeps apart from the others waits until it is off.
    if (UpdateDispelCrossing())
    {
        strikePassing();
        return;
    }

    if (mechanic(MoveOwner::Hazard, "UpdateCombatHazardAvoidance", UpdateCombatHazardAvoidance()))
    {
        if (_carriedActive && _carriedHasSpot && !_carriedMoving && !_hazardAvoidActive && !BotRecoveryOrders::Owns(me))
            RefreshCarriedTarget(anchor);
        else if (_blockHolds)
            StrikeFromHeldSpot(anchor);
        else
            strikePassing();
        return;
    }

    // A ranged or healing member walks to where a coming cast finds the party gathered; what needs no standing still it casts on the way.
    if (UpdateEncounterGather())
    {
        ClaimMove(MoveOwner::Stand, "UpdateEncounterGather", claimNow + MOVE_CLAIM_HOLD_MS);
        strikePassing();
        return;
    }

    // Only the puller starts a fight: a walk past a creature nobody has pulled is led round it, whichever layer issued it.
    bool const wayHeld = _wayHolds;
    _wayHolds = BotWayOrders::Owns(me);
    if (mechanic(MoveOwner::Way, "BotWayOrders", _wayHolds))
    {
        if (BotWayOrders::InPocket(me) && ShutOffFrom(anchor, getMSTime(), "way_pocket"))
            return;
        if (!BotPassageOrders::HoldsBot(me))
            strikePassing();
        return;
    }
    if (wayHeld)
        _nextMeleeChaseRetryMs = 0;     // the chase the lane led round is issued again at once

    // A run's recovery holds this member (`BotRecoveryOrders`): a wipe mid-encounter disengages - the assist must not
    // re-acquire a target, a bare `StopPartyAssist()` holds for one tick only - and a run-back or regroup order owns the
    // member's movement, so nobody follows the puller meanwhile.
    if (BotRecoveryOrders::Owns(me))
    {
        StopPartyAssist("the run is in wipe recovery");
        StopFollow();
        return;
    }

    // While a nav-link hop owns the bot's movement, the follow
    // layer must not re-issue its own `MoveFollow` over the hop's spline - this
    // layer runs before the manager in the tick, and the manager re-emits the hop
    // after it. The far mouth is handed back to the follow the tick the hop ends.
    if (BotCrossOrders::IsCrossing(me))
        return;

    // A member using the party's boon at a gather's stand (`BotBoonOrders`) walks to it and casts its use in the fight;
    // the assist and the stand's posture wait until the cast ends. So does a member on its way to a dungeon gate's spawn, and
    // one on the party's walk past creatures it does not fight.
    if (mechanic(MoveOwner::Boon, "BotBoonOrders", ErrandHolds(me)))
    {
        StopAssistAttack();
        return;
    }

    // A member walking to the party's Refreshment Table or
    // Soulwell to take from it, or a placer standing still to cast it - the
    // run's first gather owns its movement until the take / the place.
    if (BotPrepOrders::OwnsMovement(me))
        return;

    // During the countdown of a boss the guide walks into, the member stands on its pre-pull spot at the radius's edge.
    if (BotPrepOrders::PrePullOwnsMovement(me))
        return;

    // A member that brings a caster into the stack leaves the wait point and the stand for it.
    // The claim is released only by the tick that ends it: a kick's step-in claims the same owner.
    bool const escorting = UpdateCasterEscort();
    // So does a damage dealer ordered on a kill-first creature that weakens or burns the party from out of its sight or reach.
    bool const strikeWalking = !escorting && UpdateOrderedWalk();
    // And a melee dealer whose own area aura strikes round it, to the thick of the pack; its target rules run on.
    bool const stormWalking = !escorting && !strikeWalking && UpdateStormWalk();
    if (escorting || strikeWalking || stormWalking)
        ClaimMove(MoveOwner::Kick, escorting ? "UpdateCasterEscort" : strikeWalking ? "UpdateOrderedWalk" : "UpdateStormWalk", claimNow + MOVE_CLAIM_HOLD_MS);
    else if (_escorting || _strikeWalking || _stormWalking)
        ReleaseMove(MoveOwner::Kick);
    _escorting = escorting;
    _strikeWalking = strikeWalking;
    _stormWalking = stormWalking;
    if (escorting || strikeWalking)
        return;

    // While the tank gathers a chained pull the member walks up the tank's trail to its wait point and fights only what
    // already fights the party.
    if (BotPullChainOrders::OwnsMovement(me))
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

    // The puller walks out of the fight it leaves: to the boss it brings to it, or on while its last creatures die.
    if (BotPullApproachOrders::LeavesFight(me))
        return;

    bool const assisting = UpdatePartyAssist(anchor);
    // A member walking into (or holding) its shelter from an instance hazard does not follow the tank; it still
    // fights through the assist above.
    if (!assisting && BotShelterOrders::OwnsMovement(me))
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
        // Or while the anchor uses a use link's object: the party uses it together.
        bool const linkAsk = anchor && (_stopPathCut || me->GetDistance(anchor) > BOT_NAV_HOP_MIN_ANCHOR_YARDS || BotCrossOrders::TankUsesLink(me));
        if (linkAsk
            && BotCrossOrders::TryCross(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), "follow"))
        {
            _stopCutSinceMs = 0;
            return;
        }

        // A follower whose anchor stands where its own walk does not reach (the anchor crossed a `use` link,
        // the Den's Ethereal Pyre) walks to the near mouth of the link that ends nearer the anchor and crosses it there.
        if (linkAsk
            && BotCrossOrders::TryApproach(me, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(), "follow"))
        {
            _stopCutSinceMs = 0;
            return;
        }

        // A healer whose member still bleeds stands for its casts, and follows once the member is safe.
        if (sBotRotationMgr->AftercarePatient(me))
        {
            StopFollow();
            if (me->isMoving() && !me->HasUnitState(UNIT_STATE_CASTING))
                me->StopMoving();
            return;
        }

        FollowPartyAnchor();
    }

    // The run's puller follows nobody - it is the one that
    // walks, and `BotPullerOrders` moves it to the next pack. Its state is its own
    // so the log says which of the two "no anchor" cases is true, instead of
    // blaming a missing real player for it.
    //
    // While the run holds on its *human leash* the follow layer
    // is suspended and every member's anchor resolution is nobody (`anchor` above
    // is null for the whole party, the puller included) - the layer is inert for
    // exactly as long as the leash holds, which is the same state as
    // `Bot.Follow.Enabled = 0`. That case is its own state
    // and *says nothing here*: the run's line for it is written once per hold, by
    // `BotPrepOrders::HoldHumanLeash`, and this log is per bot - five copies of one
    // run-level fact. It exists so that the two "no anchor" lines below cannot
    // blame the suspension on a missing real player (there is one: she is the
    // reason the layer is standing down).
    bool const suspended = BotPrepOrders::HumanLeashHolds(me);
    bool const puller = BotInstanceController::IsMarchAnchor(me);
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

bool BotAI::IsAssistTargetInReach(Unit* target, bool leashed, bool setAside)
{
    if (!target || !target->IsAlive())
        return false;

    // The same validity test every other attack in the framework uses (never a
    // friendly, never an unattackable, never a GM).
    if (!BotTurnMemo::MayAttack(me, target))
        return false;

    // A non-tank never takes a unit immune to every school (a boss under its encounter's shield, its adds the fight):
    // every cast at it misses. The tank keeps it, so the boss stays held where it stands.
    if (!sBotLfgMgr->IsPartyTank(me) && target->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL))
        return false;

    // A target the member cannot strike now is left alone for a moment (`SetAsideTarget`).
    if (!setAside && IsSetAside(target->GetGUID()))
        return false;

    // A creature this bot dropped as unreachable and never engaged is left alone.
    if (HoldsUnreachable(me, target->GetGUID()))
        return false;

    // A tank or melee member never takes a unit deep in an engaged encounter's no-go disk (the well's pit) that it
    // cannot hit from outside the disk.
    bool const melee = ResolveCombatPosture(me) == CombatPosture::Melee;
    if (melee && BotEncounter::MeleeUnreachableInNoGo(me, target))
        return false;

    // Nor a unit on a ledge over (or a floor under) the boss's that no walkable way joins to the boss's floor: the chase
    // to it climbs a slope the navmesh does not walk, and the way back to the boss detours round the ledge.
    if (melee && EncounterUnitOffBossFloor(target))
        return false;

    // Nor does a melee member leave a floor whose boss hurts everybody outside it: a creature of the pack fought beside that boss comes in.
    if (melee && BotBossFloorOrders::OutOfFloor(me, target))
        return false;

    // Nor one its walk to would part it from its party.
    if (PartsFromParty(target))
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
    float const leash = sBotConfig->Assist.Leash;
    if (leash <= 0.0f || !leashed)
        return true;

    // An encounter's priority add is the party's fight wherever it walks (a Restless Amani crossing the room to the
    // Soulcoil Well is met before it gets there).
    if (BotEncounter::IsPriorityAddInCombat(target))
        return true;

    bool const instance = me->GetMap()->Instanceable();
    bool fought = false;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsAlive() || member->GetMap() != me->GetMap())
            continue;

        if (instance && member != me && member->GetDistance(me) > BOT_ASSIST_INSTANCE_MEMBER_SPAN)
            continue;

        if (member->GetDistance(target) <= leash)
            return true;
        fought = fought || target->IsInCombatWith(member);
    }

    // A kill-first creature that fights the party is struck wherever it stands.
    Creature const* const creature = target->ToCreature();
    return fought && creature && BotInstanceController::IsKillFirst(me->GetMapId(), creature->GetEntry());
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
