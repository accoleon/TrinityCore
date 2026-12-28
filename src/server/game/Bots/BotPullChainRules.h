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

#ifndef TRINITYCORE_BOT_PULL_CHAIN_RULES_H
#define TRINITYCORE_BOT_PULL_CHAIN_RULES_H

#include "Define.h"
#include <algorithm>
#include <limits>
#include <vector>

/// The pull chain lane's decisions on plain values (`BotPullChainOrders`): where the members wait while the puller draws,
/// what the tagger does next, whom the gather moves, and when an order of the lane is over.
namespace BotPullChainRules
{
    /// The gather's trail: a point every 3 yd of the tank's walk; the members wait at the newest point at least 12 yd
    /// behind the tank, re-chosen every 500 ms.
    constexpr float TRAIL_STEP_YD = 3.0f;
    constexpr float TRAIL_BACK_YD = 12.0f;
    constexpr uint32 WAIT_PICK_MS = 500;
    /// The bound of a chained gather's draw, from the first creature that fights, and of the walk to that creature. A carry gather's
    /// bound counts from its start (the draws and the walk to the stand before the boss). The members stay the gather's
    /// `GATHER_GRACE_MS` longer, and `GATHER_BACK_MS` longer while the puller brings the pack to the stand.
    constexpr uint32 GATHER_MS = 45000;
    constexpr uint32 GATHER_WALK_MS = 60000;
    constexpr uint32 CARRY_GATHER_MS = 90000;
    constexpr uint32 GATHER_GRACE_MS = 5000;
    constexpr uint32 GATHER_BACK_MS = 30000;

    /// The most of a gather's waits on its walk to the first creature that its bound does not count.
    constexpr uint32 WALK_WAIT_MAX_MS = 60000;

    /// The waits of a gather's walk to its first creature after a tick of \a elapsedMs: \a waits is whether the puller stood for a
    /// patrol or in a shelter then, \a contact whether a creature of the gather fights already (the draw's own bound runs from there).
    constexpr uint32 WalkWaited(uint32 waitedMs, uint32 elapsedMs, bool waits, bool contact)
    {
        if (!waits || contact || waitedMs >= WALK_WAIT_MAX_MS)
            return waitedMs;
        return elapsedMs < WALK_WAIT_MAX_MS - waitedMs ? waitedMs + elapsedMs : WALK_WAIT_MAX_MS;
    }

    /// How long a gather has run, the waits before a jailer's leg and those of its walk (`WalkWaited`) not counted.
    struct GatherClock
    {
        bool Carry = false;
        bool Contact = false;       // a creature of the gather has fought the party
        uint32 StartMs = 0;         // since the gather began
        uint32 ContactMs = 0;       // since that first fight
    };
    /// Whether the gather is \a graceMs past its bound.
    constexpr bool GatherSpent(GatherClock const& clock, uint32 graceMs = 0)
    {
        return clock.Carry ? clock.StartMs >= CARRY_GATHER_MS + graceMs
            : clock.Contact ? clock.ContactMs >= GATHER_MS + graceMs : clock.StartMs >= GATHER_WALK_MS + graceMs;
    }
    /// The members' wait radius round a chained pull's wait point.
    constexpr float MEMBER_YD = 6.0f;
    /// The members walk up the gather's trail in steps of 8 yd.
    constexpr float WALK_STEP_YD = 8.0f;
    /// The members keep their wait point while the tank stands within this of it and the point stays clear: they stand
    /// (a healer casts) while the tank draws nearby, and walk up the trail only when it leaves their reach.
    constexpr float WAIT_KEEP_YD = 24.0f;
    /// While the puller walks on they leave it at this distance: it is as fast as they are, and what they stand longer they stay behind it.
    constexpr float WAIT_WALK_YD = TRAIL_BACK_YD + TRAIL_STEP_YD;
    /// A creature fighting the party within this of the wait point is in the members' fight: the melee members walk to it
    /// and fight it while the tank draws the next legs (the tank fights within `WAIT_KEEP_YD` of the point).
    constexpr float FIGHT_YD = 26.0f;
    /// The gather's stand at the puller: the members stand at a trail point this far behind it (a healer in reach, the melee
    /// members a step from the pack the puller holds).
    constexpr float STAND_BACK_YD = 8.0f;
    /// The wait point is the stand's spot when it lies within this of it.
    constexpr float SAME_SPOT_YD = 0.5f;
    /// A creature this near the tank is on it.
    constexpr float COMPACT_NEAR_YD = 5.0f;
    /// A coming creature farther than this is still walking in: the stand's steps do not wait for it.
    constexpr float STRAGGLER_YD = 15.0f;

    /// Whether the tank's compacting step draws in a coming creature \a yd away. One that reaches the tank with its swing
    /// (\a reaches) stops there: a large creature stands farther than `COMPACT_NEAR_YD`, and steps away from it only lead the
    /// tank off its damage dealers.
    constexpr bool Straggles(float yd, bool reaches) { return yd > COMPACT_NEAR_YD && yd <= STRAGGLER_YD && !reaches; }
    /// Whether the pack still walks up to the stand: more than this share of the \a coming creatures are farther off than `STRAGGLER_YD` (\a far).
    /// The tank's compacting steps lead away from the pack and wait until then: each lengthens the way of every creature behind.
    constexpr float WALKS_UP_SHARE = 0.2f;
    constexpr bool PackWalksUp(uint32 far, uint32 coming) { return float(far) > WALKS_UP_SHARE * float(coming); }
    /// Whether the tank's step to a spot \a spotYd from a summoner of kill-first creatures waits: the summoner stands in its own cast
    /// inside the tank's melee reach \a reachYd, so it does not follow, and the spot is outside that reach.
    constexpr bool StepLeavesSummoner(float hereYd, float spotYd, float reachYd) { return hereYd <= reachYd && spotYd > reachYd; }
    /// A tagger gives a tag creature up when it has walked to it this long without drawing it.
    constexpr uint32 TAG_MS = 15000;
    /// A tagger with a ranged tag stands this far inside the spell's range of the tag creature to cast it.
    constexpr float TAG_RANGE_MARGIN_YD = 4.0f;
    /// A ranged tagger the creatures it drew already attack tags the next pack while its health is at least this.
    constexpr float TAG_ATTACKED_HP_PCT = 50.0f;

    /// Where a run's chained pull stands.
    struct Phase
    {
        bool Gathering = false;     // the puller draws the packs or brings them to the stand
        bool Fighting = false;      // the party fights the gathered pack
        bool Wipe = false;
        bool Ending = false;
    };

    /// The gather is under way in a run that goes on.
    constexpr bool Draws(Phase const& phase) { return phase.Gathering && !phase.Wipe && !phase.Ending; }
    /// The chain is gathered or fought in a run that goes on.
    constexpr bool Lasts(Phase const& phase) { return (phase.Gathering || phase.Fighting) && !phase.Wipe && !phase.Ending; }
    /// A member other than the tank damages the pack's healthiest creature first.
    constexpr bool Focuses(Phase const& phase, bool tank, bool packEmpty) { return Lasts(phase) && !tank && !packEmpty; }
    /// The pack stacks on the tank: from the stand's start (\a standAtMs, 0: not reached) to the fight's end.
    constexpr bool Stacks(Phase const& phase, uint32 standAtMs) { return standAtMs && Lasts(phase); }
    /// A member does not charge a creature that is still on its way to the tank (\a moves, \a onTank) and would be met further from it
    /// than the stand (\a landToTankYd): it comes by itself, and out there it and what runs with it turn on whoever strikes first.
    /// One left behind (\a nowToTankYd from the stand) charges all the same when it lands near the stand and that much nearer to it.
    constexpr float CHARGE_NEAR_YD = 15.0f;
    constexpr float CHARGE_GAIN_YD = 8.0f;
    constexpr bool ChargeWaits(bool moves, bool onTank, float landToTankYd, float nowToTankYd)
    {
        return moves && onTank && landToTankYd > STAND_BACK_YD && !(landToTankYd <= CHARGE_NEAR_YD && nowToTankYd - landToTankYd >= CHARGE_GAIN_YD);
    }
    /// The gathered pack is the party's fight once the gather ends.
    constexpr bool FightsAfter(Phase const& phase, bool tankAlive) { return !phase.Wipe && !phase.Ending && tankAlive; }

    /// The puller stands at the wait point for the pack to close on it no longer than this.
    constexpr uint32 COLLAPSE_MS = 8000;
    /// Whether the stand has the pack's time to close on it behind it (\a collapseMs since it began, 0: not begun): the members fight from then on, even
    /// while the gather goes on because the puller has stepped off the point. A pack carried to a boss (\a carry) is still walked there.
    constexpr bool CollapseSpent(uint32 collapseMs, bool carry) { return !carry && collapseMs >= COLLAPSE_MS; }

    /// The gather moves the member: not the tank, a pack is committed, and the gather is within its bound and the grace after it
    /// (\a back: the puller brings the pack to the stand).
    constexpr bool OwnsMember(Phase const& phase, bool tank, bool packEmpty, GatherClock const& clock, bool back)
    {
        return Draws(phase) && !tank && !packEmpty && !GatherSpent(clock, back ? GATHER_BACK_MS : GATHER_GRACE_MS);
    }

    // ---- the wait point ---------------------------------------------------------------------------------------------

    /// The members' stop point keeps this far from the nearest creature of the gather that does not fight yet: its notice radius
    /// and the members' wait radius.
    constexpr float STOP_CLEAR_YD = 20.0f + MEMBER_YD;
    /// The gather's stop point is the pull's hold spot, else the place the tank begins from: a hold spot at the pack itself is a
    /// place to fight, and members sent there before the pack is drawn walk into it alone. Yards to the nearest undrawn creature.
    constexpr bool StopsAtHoldSpot(float spotPackYd, float tankPackYd) { return spotPackYd >= STOP_CLEAR_YD || spotPackYd >= tankPackYd; }
    /// Until the tank's trail has its first point the members wait at the stop point; a `Party` stand has its own point.
    constexpr bool WaitsAtStop(bool partyStand, bool trailEmpty) { return !partyStand && trailEmpty; }
    constexpr bool AddsTrailPoint(float lastPointYd) { return lastPointYd >= TRAIL_STEP_YD; }
    /// Whether the tank dashed since the trail's last point. The members' point lies on the trail behind the tank: without points over the dash it is
    /// the place the tank left, and they walk back to it. The points go along the tank's walked way \a wayYd to it unless that leads round something.
    constexpr float TRAIL_DASH_STRETCH = 1.3f;
    constexpr bool FillsTrail(float lastPointYd, float wayYd) { return lastPointYd >= TRAIL_STEP_YD * 2.0f && wayYd <= lastPointYd * TRAIL_DASH_STRETCH; }
    /// The wait point is looked at again (\a waitMs 0: never yet).
    constexpr bool PicksWait(uint32 waitMs, uint32 sinceMs) { return !waitMs || sinceMs >= WAIT_PICK_MS; }
    /// The tank is near enough to the wait point for the members to keep it, if it stands clear.
    constexpr bool WaitInReach(float tankYd) { return tankYd <= WAIT_KEEP_YD; }
    constexpr bool KeepsWait(float tankYd, bool tankWalks) { return tankWalks ? tankYd <= WAIT_WALK_YD : WaitInReach(tankYd); }

    /// While the puller of a gather draws or walks on to a `Party` stand, the party goes with it: the members' point is the newest of its
    /// trail this far behind it, chosen again once the puller walked `TRAIL_STEP_YD` on or, standing, is `FOLLOW_KEEP_YD` away. The party of a
    /// logged key runs two seconds behind its tank, 8 to 20 yd, among the creatures that chase it.
    constexpr float FOLLOW_BACK_YD = 8.0f;
    constexpr float FOLLOW_KEEP_YD = 15.0f;
    constexpr bool KeepsFollow(float tankYd, bool tankWalks) { return tankYd <= (tankWalks ? FOLLOW_BACK_YD + TRAIL_STEP_YD : FOLLOW_KEEP_YD); }
    /// A drawn creature keeps the members off a point of the trail only when it does not go for the puller: one that does runs past them.
    constexpr bool BarsFollow(bool goesForPuller, float creatureYd, float keepYd) { return !goesForPuller && creatureYd < keepYd; }
    /// How much of the margin round an undrawn creature that stands a point the puller itself walked over may lack: the creature did not notice it.
    constexpr float FOLLOW_MARGIN_LESS_YD = 1.5f;
    /// A member this far from its point cuts off a bend of the puller's trail by its own way where that passes no undrawn creature and saves this much.
    constexpr float FOLLOW_SHORT_YD = 12.0f;
    constexpr float FOLLOW_SAVES_YD = 8.0f;
    constexpr bool LooksForShortWay(float trailYd, float straightYd) { return trailYd >= FOLLOW_SHORT_YD && trailYd - straightYd >= FOLLOW_SAVES_YD; }
    /// One this far from it spends a speed spell on the way; the healer from a shorter way on, as its reach carries the puller.
    constexpr float FOLLOW_SPEED_YD = 15.0f, FOLLOW_SPEED_HEALER_YD = 10.0f;
    constexpr float FollowSpeedYd(bool healer) { return healer ? FOLLOW_SPEED_HEALER_YD : FOLLOW_SPEED_YD; }
    /// Members that wait apart from the puller's draw leave for the stand this much sooner than they need: ahead of the pack it brings past them.
    constexpr float APART_LEAD_SEC = 3.0f;
    /// Where the member goes on: behind the puller, also on its walk to the stand while the puller is the nearer one to it (\a pullerStandYd,
    /// \a memberStandYd) and has not reached it (\a stands). A puller that comes back past its members is met at the stand.
    constexpr bool GoesWithPuller(bool followSet, bool regroups, bool stands, float pullerStandYd, float memberStandYd)
    {
        return followSet && !stands && (!regroups || pullerStandYd < memberStandYd);
    }

    /// Whether a member fights on where it is while the puller draws the next pack: what the puller left still fights the party (\a leftoverFights)
    /// and the pack comes to the \a marked place of that fight, or a creature near the member summons creatures killed first (\a summoner):
    /// left alive, it summons them behind a party on its way.
    constexpr bool StaysToFight(bool marked, bool puller, bool leftoverFights, bool summoner)
    {
        return !puller && ((marked && leftoverFights) || summoner);
    }

    /// The newest of the trail's points from \a first on that lies at least \a backYd from the tank and stands clear;
    /// \a count when none does. \a clear is asked only of points far enough back.
    template<typename YardsOf, typename ClearOf>
    constexpr uint32 NewestClear(uint32 count, uint32 first, float backYd, YardsOf&& yardsOf, ClearOf&& clear)
    {
        for (uint32 i = count; i-- > first;)
            if (yardsOf(i) >= backYd && clear(i))
                return i;
        return count;
    }

    /// A member nearer the stand than the shared wait point by more than its radius left for the stand: it does not turn back.
    constexpr bool StaysAhead(float standYd, float waitStandYd) { return standYd + MEMBER_YD < waitStandYd; }
    /// The members already wait at the stand's spot.
    constexpr bool AtStandSpot(float waitToStandYd) { return waitToStandYd < SAME_SPOT_YD; }

    /// The trail point of 0 to \a last a member stands at: the newest one within a step of it, else the nearest. A trail that comes by
    /// the same place again is not walked round once more.
    template<typename YardsOf>
    constexpr uint32 TrailFrom(uint32 last, YardsOf&& yardsOf)
    {
        uint32 from = 0;
        float best = std::numeric_limits<float>::max();
        for (uint32 i = last + 1; i-- > 0;)
        {
            float const yd = yardsOf(i);
            if (yd < WALK_STEP_YD)
                return i;
            if (yd < best)
            {
                best = yd;
                from = i;
            }
        }
        return from;
    }

    /// The trail's point the walk to the stand leads up to: \a nearest, the one nearest the stand, unless the member is past it (\a from, the point it
    /// stands at). The puller leads round then, and the member goes on behind it to the trail's end.
    constexpr uint32 TrailTo(uint32 count, uint32 nearest, uint32 from) { return count && from > nearest ? count - 1 : nearest; }

    /// The trail point a member walks to next on its way to the wait point \a waitIdx: from the point it stands at (`TrailFrom`), the first
    /// one a step away; \a count: the wait point itself (no trail, the trail's end is in reach, or the member, \a waitYd from
    /// the wait point, is nearer it than that end is, \a endToWaitYd: a `Party` stand's spot lies off the trail).
    template<typename YardsOf>
    constexpr uint32 NextTrailPoint(uint32 count, uint32 waitIdx, float waitYd, float endToWaitYd, YardsOf&& yardsOf)
    {
        if (!count || waitYd < endToWaitYd)
            return count;
        uint32 const last = std::min(waitIdx, count - 1);
        uint32 k = TrailFrom(last, yardsOf);
        while (k < last && yardsOf(k) < WALK_STEP_YD)
            ++k;
        return k == last && yardsOf(k) < WALK_STEP_YD ? count : k;
    }

    /// The trail point the member goes to from \a next on (up to \a last) while lasting ground covers it (\a covered): the first one out of
    /// it, for a walk that ends in such ground stops at its rim for as long as the ground lasts. \a next when the ground covers them all.
    template<typename Covered>
    constexpr uint32 DryTrailPoint(uint32 next, uint32 last, Covered&& covered)
    {
        for (uint32 i = next; i <= last; ++i)
            if (!covered(i))
                return i;
        return next;
    }
    /// Whether a follower leaves the short way to its place behind the puller for the trail: the short way's step lies in lasting ground
    /// (\a stepCovered), where the walk has no way out to cross to, and the trail has a point out of it (\a trailDry).
    constexpr bool LeavesShortWay(bool inCombat, bool stepCovered, bool trailDry) { return inCombat && stepCovered && trailDry; }
    /// Whether a member on its way to the stand (\a toStand) leaves the next step of that way for the stand itself: the step lies in lasting ground
    /// (\a stepCovered), where the walk would wait at the rim for as long as the ground lasts, and the stand does not.
    constexpr bool StraightToStand(bool toStand, bool inCombat, bool stepCovered, bool standCovered)
    {
        return toStand && inCombat && stepCovered && !standCovered;
    }
    /// How long a member waits at the rim of lasting ground that closes its way behind the puller before it crosses: the puller is a second's
    /// walk further every second, and one that stays is out of the healer's reach. The healer itself does not wait (`HealerKeepsUpWithDraw`),
    /// nor does a member that goes with the draw or to its stand (\a withDraw) with the health to cross.
    constexpr uint32 GROUND_HOLD_MS = 1500;
    constexpr float GROUND_CROSS_HP_PCT = 50.0f;
    constexpr uint32 GroundHoldMs(bool healerKeepsUp, bool withDraw, float healthPct)
    {
        return healerKeepsUp || (withDraw && healthPct >= GROUND_CROSS_HP_PCT) ? 0 : GROUND_HOLD_MS;
    }
    /// A wait point or stand that lies in lasting ground is taken up to this far beside it.
    constexpr float GROUND_ASIDE_YD = 12.0f;

    /// Whether the member's next step begins now: it does not walk (\a walking), or the step under way ends in \a leftYd and the next one,
    /// \a nextYd from it, goes on beyond. A step begun only once the last one ended stops the member at every trail point.
    constexpr float STEP_JOIN_YD = 4.0f;
    constexpr bool BeginsStep(bool walking, float leftYd, float nextYd)
    {
        return !walking || (leftYd <= STEP_JOIN_YD && nextYd > leftYd + TRAIL_STEP_YD);
    }

    /// Whether the walk under way leads the member off: it ends \a endToStepYd from the next step, and \a endToWaitYd from the point the member
    /// is to go to, farther than the member stands (\a waitYd). Such a walk is of an earlier order and is not walked to its end.
    constexpr bool LeadsOff(float endToStepYd, float endToWaitYd, float waitYd)
    {
        return endToStepYd > TRAIL_STEP_YD && endToWaitYd > waitYd;
    }

    /// Whether the tank's trail leads the member nearer the stand than it is: a point ahead of the one it stands at lies nearer the stand.
    template<typename YardsOf, typename StandYdOf>
    constexpr bool TrailLeads(uint32 count, float standYd, YardsOf&& yardsOf, StandYdOf&& standYdOf)
    {
        if (!count)
            return false;
        uint32 const from = TrailFrom(count - 1, yardsOf);
        uint32 to = 0;
        for (uint32 i = 1; i < count; ++i)
            if (standYdOf(i) < standYdOf(to))
                to = i;
        return to > from && standYdOf(to) < standYd;
    }

    /// The member's walk to the stand up the tank's trail, in yards: from the trail point it stands at over the points between to the one
    /// nearest the stand, and from there to it. A member nearer the stand than that point walks straight (\a standYd).
    template<typename YardsOf, typename StandYdOf, typename StepYdOf>
    constexpr float TrailWalkYd(uint32 count, float standYd, YardsOf&& yardsOf, StandYdOf&& standYdOf, StepYdOf&& stepYdOf)
    {
        if (!count)
            return standYd;
        uint32 const from = TrailFrom(count - 1, yardsOf);
        uint32 to = 0;
        for (uint32 i = 1; i < count; ++i)
            if (standYdOf(i) < standYdOf(to))
                to = i;
        if (standYd <= standYdOf(to) || to <= from)
            return standYd;
        float yd = yardsOf(from) + standYdOf(to);
        for (uint32 i = from; i < to; ++i)
            yd += stepYdOf(i);
        return yd > standYd ? yd : standYd;
    }

    /// Whether a member leaves the trail for the stand: its own walked way there (\a ownYd, negative: none) passes no creature that is not
    /// drawn (\a clear) and is shorter than the trail's (\a trailYd). It is looked at again every `OWN_WAY_MS`, sampled every
    /// `OWN_WAY_STEP_YD` up to `OWN_WAY_STAND_YD` from the stand, where the member stops short of the stand's own pack.
    constexpr uint32 OWN_WAY_MS = 1000;
    constexpr float OWN_WAY_STEP_YD = 8.0f;
    constexpr float OWN_WAY_LEG_STEPS = 3.0f;      // it walks three samples at a time
    constexpr float OWN_WAY_STAND_YD = 25.0f;
    constexpr bool TakesOwnWay(bool clear, float ownYd, float trailYd) { return clear && ownYd >= 0.0f && ownYd < trailYd; }
    /// Where the trail does not lead nearer the stand yet, the own way may be this many times the straight line.
    constexpr float OWN_WAY_STRETCH = 1.6f;
    constexpr float OwnWayMaxYd(bool trailLeads, float trailYd, float standYd) { return trailLeads ? trailYd : standYd * OWN_WAY_STRETCH; }
    /// Whether the member has a way to the stand: its own, the trail's, or the stand is beside it. Without one it stays on the trail:
    /// the straight way may end before creatures nobody draws.
    constexpr bool HasWay(float ownYd, bool trailLeads, float standYd) { return ownYd >= 0.0f || trailLeads || standYd <= OWN_WAY_STAND_YD; }

    /// A damage dealer goes to the known place of a stand at the puller by its own way, while the puller still draws on past it, once it would come
    /// there (\a memberSec) after the puller (\a pullerSec), or near the place no more than this long before it: until then it goes with the puller,
    /// for a member out by itself takes what the drawn creatures shoot, out of the healer's reach. One that left for it (\a left) goes on, and stands
    /// before a creature the puller has yet to draw. The whole of the way must be \a open: nothing stands on it but what the puller draws before
    /// the member comes there (`DrawnInTime`).
    constexpr float AHEAD_LEAD_SEC = 4.0f;
    constexpr float AHEAD_NEAR_YD = 40.0f;
    /// The first of the way it walks is clear of what is not drawn (\a clearYd): two samples of it, or all of it. The puller draws the rest open ahead of it.
    constexpr float AHEAD_CLEAR_YD = OWN_WAY_STEP_YD * 2.0f;
    constexpr bool GoesAhead(bool left, bool open, float pullerSec, float memberSec, float wayYd, float clearYd)
    {
        return open && wayYd >= 0.0f && (left || (memberSec + (wayYd <= AHEAD_NEAR_YD ? AHEAD_LEAD_SEC : 0.0f) >= pullerSec && (clearYd >= AHEAD_CLEAR_YD || clearYd >= wayYd)));
    }
    constexpr float AHEAD_DRAW_SEC = 2.0f;
    constexpr bool DrawnInTime(float drawSec, float memberSec) { return drawSec <= memberSec + AHEAD_DRAW_SEC; }
    /// It stops short of the place, where the pack will stand: a ranged member at its casting distance, a melee member beside it.
    constexpr float AHEAD_RANGED_YD = 18.0f;
    constexpr float AHEAD_MELEE_YD = 8.0f;
    constexpr float AheadStopYd(bool melee) { return melee ? AHEAD_MELEE_YD : AHEAD_RANGED_YD; }
    /// The yards of its next leg on that way; 0: it is there.
    constexpr float AheadLegYd(float wayYd, float clearYd, float stopYd)
    {
        return std::max(0.0f, std::min({ OWN_WAY_STEP_YD * OWN_WAY_LEG_STEPS, clearYd, wayYd - stopYd }));
    }

    /// A member a drawn creature goes for while the puller draws goes to the puller, whose strikes and taunt take it over: nobody
    /// answers it at the wait point. The tagger brings its own packs to the stand.
    constexpr float PULLER_BESIDE_YD = 8.0f;
    constexpr uint32 PULLER_WAY_MS = 400;
    constexpr float PULLER_WAY_STEP_YD = 4.0f;
    constexpr float PULLER_WAY_LEG_YD = 20.0f;
    constexpr bool GoesToPuller(bool tagger, bool attacked, float pullerYd) { return !tagger && attacked && pullerYd > PULLER_BESIDE_YD; }
    /// The same at the stand, where members fight from their own places: only where the puller's taunt does not answer it, a creature out of
    /// the taunt's reach (\a creatureYd: to the puller, the farthest of them) or a second one on the member (\a attackers).
    constexpr float PULLER_TAUNT_YD = 28.0f;
    constexpr bool GoesToHeldPuller(uint32 attackers, float creatureYd, float pullerYd)
    {
        return attackers && pullerYd > PULLER_BESIDE_YD && (attackers > 1 || creatureYd > PULLER_TAUNT_YD);
    }
    /// How far the member walks on such a way \a wayYd long, sampled every `PULLER_WAY_STEP_YD`: up to the last point before one within an
    /// undrawn creature's reach, a leg of `PULLER_WAY_LEG_YD` at most, and to `PULLER_BESIDE_YD` of the puller. 0: it stays.
    template<typename ClearAt>
    constexpr float PullerLegYd(float wayYd, ClearAt&& clearAt)
    {
        float const goalYd = std::min(wayYd - PULLER_BESIDE_YD * 0.5f, PULLER_WAY_LEG_YD);
        float yd = 0.0f;
        while (yd < goalYd)
        {
            float const next = std::min(yd + PULLER_WAY_STEP_YD, goalYd);
            if (!clearAt(next))
                break;
            yd = next;
        }
        return yd;
    }

    /// While the puller draws or brings the pack back, one member with a ready interrupt stays in reach of a caster left behind whose grave
    /// cast is due (\a dueMs, negative: none is): the puller runs on, and the cast would end with nobody in reach.
    constexpr float CASTER_BEHIND_YD = 20.0f;
    constexpr int32 CASTER_DUE_MS = 8000;
    constexpr bool KeptNear(int32 dueMs, float pullerYd) { return dueMs >= 0 && dueMs <= CASTER_DUE_MS && pullerYd >= CASTER_BEHIND_YD; }
    /// How far from the caster it stays: a short interrupt (\a rangeYd) a few steps outside its range, which the cast's time covers, a long one
    /// inside it.
    constexpr float SHORT_KICK_YD = 15.0f;
    constexpr float KeptNearYd(float rangeYd) { return rangeYd <= SHORT_KICK_YD ? rangeYd + 6.0f : rangeYd - 4.0f; }

    /// A member that could stay: \a Ready: its interrupt is back when the cast begins; \a WalkYd: what it has to walk; \a HealerYd: from the
    /// place it would stand to the healer; \a Was: it stays there already.
    struct Stayer
    {
        bool Ready = false;
        bool Healer = false;
        bool Attacked = false;      // a creature goes for it
        float WalkYd = 0.0f;
        float HealerYd = 0.0f;
        bool Was = false;
    };
    /// The one of \a members that stays with the caster: the one that does already, else the one with the least to walk, never the healer,
    /// one a creature goes for, or one that would leave the healer's reach \a healYd. \a members' size: nobody.
    inline std::size_t StayerOf(std::vector<Stayer> const& members, float healYd)
    {
        std::size_t best = members.size();
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            Stayer const& member = members[i];
            if (!member.Ready || member.Healer || member.Attacked || member.HealerYd > healYd)
                continue;
            if (best == members.size() || (member.Was != members[best].Was ? member.Was : member.WalkYd < members[best].WalkYd))
                best = i;
        }
        return best;
    }

    constexpr bool AtWait(float waitYd) { return waitYd <= MEMBER_YD; }
    constexpr bool InMembersFight(float creatureToWaitYd) { return creatureToWaitYd <= FIGHT_YD; }
    /// A melee member's fight inside the members' reach places it; the tagger walks to the stand first.
    constexpr bool FightPlaces(bool tagger, float waitYd) { return tagger ? AtWait(waitYd) : InMembersFight(waitYd); }

    /// What the wait asks of the member's feet: walk to the point, stop following or chasing, or nothing.
    enum class WaitMove : uint8 { Walk, Settle, Stand };
    /// A member that goes with the puller walks up to its point: one that stands a wait radius short of it falls that much farther behind.
    constexpr float FOLLOW_AT_YD = 2.0f;
    constexpr WaitMove WaitMoveOf(float waitYd, bool chasesOrFollows, bool goesWithPuller = false)
    {
        return waitYd > (goesWithPuller ? FOLLOW_AT_YD : MEMBER_YD) ? WaitMove::Walk : chasesOrFollows ? WaitMove::Settle : WaitMove::Stand;
    }

    // ---- the tagger -------------------------------------------------------------------------------------------------

    /// The tagger is away from the stand with the packs it tagged.
    constexpr bool TagsAway(Phase const& phase, bool tagger, float waitYd) { return Draws(phase) && tagger && !AtWait(waitYd); }

    /// `Handback`: the creatures it drew attack the tagger, so the packs left go back to the puller. `Start`: a new tag
    /// creature. `GiveUp`: the creature did not join in time.
    enum class TagCall : uint8 { Handback, Start, GiveUp, GoOn };

    /// \a same: the tag creature is the one it walks to already, for \a sinceMs. \a tagged: it walked to another before.
    constexpr TagCall TagCallOf(bool same, bool tagged, bool attacked, bool ranged, float healthPct, uint32 sinceMs)
    {
        if (same)
            return sinceMs >= TAG_MS ? TagCall::GiveUp : TagCall::GoOn;
        return tagged && attacked && (!ranged || healthPct < TAG_ATTACKED_HP_PCT) ? TagCall::Handback : TagCall::Start;
    }

    /// The guide's tag creatures go with the place of its stand: a stand moved farther than this has none.
    constexpr float TAGS_KEEP_YD = 30.0f;
    constexpr bool KeepsTags(float standMovedYd) { return standMovedYd <= TAGS_KEEP_YD; }
    /// The tagger casts its tag no sooner than this before the creature would have to run to be at the stand with the puller (\a tagStandYd: its way
    /// there, \a pullerSec: the puller's draws and walk left). One tagged sooner chases the puller, which the threat redirect sends it after, over the
    /// whole draw, runs past the members and turns on them. The logged taggers' creatures start 4 to 11 s before the stand, by their way to it.
    constexpr float TAG_AHEAD_SEC = 4.0f;
    constexpr float TAG_CREATURE_YDS = 7.0f;
    constexpr bool TagWaits(float tagStandYd, float pullerSec) { return pullerSec > tagStandYd / TAG_CREATURE_YDS + TAG_AHEAD_SEC; }
    /// Once the puller walks back, a tag still goes ahead when the tagger brings its pack to the stand no later than this
    /// after the puller.
    constexpr float TAG_LATE_SEC = 5.0f;
    /// Once the stand began, a tag the tagger already walks to is still cast when it stands in range within this.
    constexpr float TAG_LANDS_SEC = 2.0f;
    constexpr bool TagLands(float toTagYd, float speed) { return toTagYd <= TAG_LANDS_SEC * std::max(1.0f, speed); }
    /// \a toTagYd: the tagger's walk to where it casts; \a tagStandYd: from the creature to the stand; \a pullerStandYd: the
    /// puller's way left to the stand. Speeds in yards a second.
    constexpr bool TagsLate(float toTagYd, float tagStandYd, float speed, float pullerStandYd, float pullerSpeed)
    {
        return (toTagYd + tagStandYd) / std::max(1.0f, speed) <= pullerStandYd / std::max(1.0f, pullerSpeed) + TAG_LATE_SEC;
    }

    constexpr float TagRange(float spellRangeYd) { return std::max(5.0f, spellRangeYd - TAG_RANGE_MARGIN_YD); }
    /// The walk to the tag creature is given again when none is under way or the creature is new.
    constexpr bool WalksToTag(bool walking, bool started) { return !walking || started; }

    // ---- the pack at the gather's end -------------------------------------------------------------------------------

    /// A living creature of the chain that never joined leaves the pack; a later pull takes it.
    constexpr bool LeavesPack(bool alive, bool fights) { return alive && !fights; }
    /// A living creature that attacks a member joins it.
    constexpr bool JoinsPack(bool playerControlled, bool alive, bool known) { return !playerControlled && alive && !known; }

    /// Whether a gather that ends is gathered again by the next pull of one of its creatures: its pull was let go (\a letGo) before any of it
    /// fought the party (\a contact), so its packs still stand as the route gathers them.
    constexpr bool GathersAgain(bool letGo, bool contact) { return letGo && !contact; }
    /// ... or it drew a part of its creatures (\a contact) and left \a left of them standing, in a run that goes on (\a goesOn). Each such gather
    /// fights some of them, so it ends.
    constexpr bool Resumes(uint32 left, bool contact, bool goesOn) { return left != 0 && contact && goesOn; }

    // ---- the orders -------------------------------------------------------------------------------------------------

    enum class Order : uint8 { Tag, Wait, Stack };
    /// `Done`: the member did what it was told; `Over`: the chain no longer needs it.
    enum class OrderEnd : uint8 { Open, Done, Over };

    /// How an order of the gather that began with it (\a sameChain) stands. \a tagStands: the tagger still goes for the
    /// order's creature; \a tagJoined: that creature fights the party or is dead; \a atWait: the member stood at its wait point.
    constexpr OrderEnd EndOf(Order order, Phase const& phase, bool sameChain, uint32 standAtMs, bool tagStands, bool tagJoined, bool atWait)
    {
        bool const goesOn = sameChain && !phase.Wipe && !phase.Ending;
        switch (order)
        {
            case Order::Tag:
                return goesOn && phase.Gathering && tagStands ? OrderEnd::Open : tagJoined ? OrderEnd::Done : OrderEnd::Over;
            case Order::Wait:
                return goesOn && phase.Gathering ? OrderEnd::Open : goesOn && atWait ? OrderEnd::Done : OrderEnd::Over;
            case Order::Stack:
                return goesOn && Stacks(phase, standAtMs) ? OrderEnd::Open : goesOn ? OrderEnd::Done : OrderEnd::Over;
        }
        return OrderEnd::Over;
    }
}

#endif // TRINITYCORE_BOT_PULL_CHAIN_RULES_H
