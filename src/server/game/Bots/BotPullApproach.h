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

#ifndef TRINITYCORE_BOT_PULL_APPROACH_H
#define TRINITYCORE_BOT_PULL_APPROACH_H

#include "BotPullTypes.h"
#include "Define.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>
#include <vector>

/// The controller's pull walk planner: the order a chained pull's creatures are drawn in, and the walk of the puller to
/// each of them, kept out of the aggro radius of every creature the pull does not take (a spawn off the run's pull route,
/// a pack the route pulls later). A straight walk that enters such a radius goes round it by rim waypoints; a walk with no
/// way round is named. Pure geometry on plain numbers (x, y on the floor): `BotPullApproachOrders` reads the world into it
/// and issues the walks to the puller.
namespace BotPullApproach
{
    /// A creature the approach must not wake: where it stands and its aggro radius with the walk's margin.
    struct Threat
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        uint64 Id = 0;
    };

    /// A creature a chained pull draws: where it stands and its group (the route pull it belongs to; 0 when the run has
    /// no route).
    struct Stop
    {
        float X = 0.0f;
        float Y = 0.0f;
        uint32 Group = 0;
        uint64 Link = 0;    // creatures of one group sharing a nonzero link aggro together (a formation whose members assist each other)
    };

    /// The group (`Stop::Group`) of a creature of a gather on a route: that of its route pull \a pull on a \a named route, one for all else. What the
    /// chain does not list (\a ordinal at its maximum) stays last.
    constexpr uint32 GatherGroup(uint32 ordinal, bool named, uint32 pull)
    {
        return ordinal == UINT32_MAX ? ordinal : named ? pull : 0;
    }

    /// The order the puller standing at \a from draws \a stops in (indexes into \a stops): group by group in ascending
    /// group order, each group's creatures nearest first from where the walk stands (the previous creature drawn).
    TC_GAME_API std::vector<uint32> GatherOrder(Point from, std::vector<Stop> const& stops);

    /// The packs a chained pull draws, in the order the puller standing at \a from draws them (indexes into \a stops): a
    /// pack is the stops of one group joined by a chain of neighbours within \a linkYd of each other (a creature drawn calls
    /// those within its assistance radius) or sharing a nonzero link. Packs go group by group in ascending group order, each
    /// group's nearest pack first from where the walk stands (the previous pack's nearest member); a pack's members nearest
    /// first from there. With a \a stand (where the puller brings the packs) each group's packs go in the order of the shortest
    /// walk through them that ends at it (`ShortestWalk`).
    TC_GAME_API std::vector<std::vector<uint32>> GatherPacks(Point from, std::vector<Stop> const& stops, float linkYd, Point const* stand = nullptr);

    /// The most points `ShortestWalk` orders; it keeps the given order of more.
    constexpr std::size_t SHORTEST_WALK_MAX = 8;
    /// Another order replaces the given one when its walk is shorter by more than this.
    constexpr float SHORTEST_WALK_GAIN_YD = 5.0f;

    /// The order (indexes into \a points) of the shortest straight-line walk from \a from through every point to \a to.
    TC_GAME_API std::vector<uint32> ShortestWalk(Point from, std::vector<Point> const& points, Point to);

    /// Where a tank at \a from may hold its pack against an immobile enemy at \a anchor so that the pack's cleave reaches it: 16
    /// bearings on a ring at each of \a reaches round it, the cheapest first (the walk there plus 1.5 times the distance kept
    /// from the enemy). More than 4 yd from it the near side costs more: the pack that follows the tank then stands behind it, out of the cleave's
    /// reach of the enemy.
    TC_GAME_API std::vector<Point> StackSpots(Point from, Point anchor, std::vector<float> const& reaches);

    /// The ends of one step of at most \a stepYd from \a from toward \a to: straight, then turned 22.5, 45 and 67.5 degrees to
    /// each side. Each ends nearer \a to than \a from is.
    TC_GAME_API std::vector<Point> StackSteps(Point from, Point to, float stepYd);

    /// The index of the first threat (in walk order) whose disk the walk from \a from through \a points enters, or -1.
    TC_GAME_API int32 FirstOnWalk(Point from, std::vector<Point> const& points, std::vector<Threat> const& threats);

    /// The index into \a threats of the first threat (nearest \a from along the segment) whose disk the segment from \a from
    /// to \a to enters, or -1. A disk that already holds \a from is not counted (the walker is inside it already).
    /// \a along receives the distance from \a from to the segment's nearest point to that threat.
    TC_GAME_API int32 FirstOnSegment(Point from, Point to, std::vector<Threat> const& threats, float* along = nullptr);

    /// A walk at \a speed yards a second that crosses a ground area of \a radius at its widest is out of it this soon: it goes on
    /// instead of turning back.
    constexpr float WALK_THROUGH_SEC = 1.2f;
    constexpr bool WalksThrough(float radius, float speed) { return speed > 0.0f && 2.0f * radius <= speed * WALK_THROUGH_SEC; }
    /// The same for a member on its way to its wait point \a waitYd from the area's centre. One that brings a caster into the stack (\a escorting)
    /// stands at the caster or walks to it, not to the wait point.
    constexpr bool MemberWalksThrough(bool escorting, bool atWait, float waitYd, float radius, float reach, float speed)
    {
        return !escorting && !atWait && waitYd > radius + reach && WalksThrough(radius, speed);
    }

    /// Whether a bot's walk of a gather may be what takes it out of an area: not the movement of a member's own escape from it
    /// (\a escaping). The tank's walk goes on whatever else moved it.
    constexpr bool WalkLeavesGround(bool escaping, bool tank) { return tank || !escaping; }

    /// Whether \a point lies in one of \a grounds.
    inline bool InGround(Point point, std::vector<Threat> const& grounds)
    {
        return std::any_of(grounds.begin(), grounds.end(), [&](Threat const& ground)
            { return std::hypot(ground.X - point.first, ground.Y - point.second) <= ground.Radius; });
    }

    /// Whether the last yards of a walk back to the stand end here: \a from stands in one of \a grounds (lasting ground areas) or
    /// the way to \a to crosses one.
    TC_GAME_API bool EndsAtGround(Point from, Point to, std::vector<Threat> const& grounds);

    /// A member closes on the gather's stand no earlier than the puller: once the puller needs no longer to come within
    /// `MEMBERS_CLOSE_YD` of the stand than it does (\a memberSec, \a pullerSec: `SecToStand` of each), or is there. The members' shared
    /// wait point becomes the stand once each of them may go.
    /// In the +19 to +25 references no damage dealer stands within 12 yd of the stand before the tank does, and the members are
    /// beside it 2 to 5 s after its stand begins.
    constexpr float MEMBERS_CLOSE_YD = 12.0f;
    /// The nearest the members' wait point comes to the stand while the puller draws: its way out can pass the stand, and the
    /// references' members wait 20 yd off it or farther.
    constexpr float MEMBERS_WAIT_YD = 20.0f;
    constexpr float SecToStand(float standYd, float speed)
    {
        return standYd <= MEMBERS_CLOSE_YD ? 0.0f : (standYd - MEMBERS_CLOSE_YD) / (speed > 1.0f ? speed : 1.0f);
    }
    constexpr bool MemberCloses(float pullerSec, float memberSec) { return pullerSec <= 0.0f || pullerSec <= memberSec; }
    TC_GAME_API bool MembersClose(float pullerSec, std::vector<float> const& memberSec);

    /// The members' wait point follows the puller's walk by its points nearer the stand. A walk that leads round to a stand still
    /// `WAIT_ROUND_YD` from the puller comes no nearer to it for a long while: there every later point counts that lies no more than `WAIT_ASIDE_YD`
    /// farther from the stand (\a pointStandYd) than the nearest the wait point was (\a nearestStandYd), or the members set out when the puller is almost there.
    constexpr float WAIT_ROUND_YD = 60.0f;
    constexpr float WAIT_ASIDE_YD = 12.0f;
    constexpr bool WaitFollows(float pointStandYd, float nearestStandYd, float pullerStandYd)
    {
        return pullerStandYd > WAIT_ROUND_YD && pointStandYd > WAIT_ROUND_YD && pointStandYd <= nearestStandYd + WAIT_ASIDE_YD;
    }

    /// How far the members keep from the creatures the puller draws. A pack the puller brings back comes at the members: they stay out
    /// of its way (`DRAWN_BACK_YD`). One it does not bring back past them (\a walkBackYd, from the last draw to the stand, is no
    /// longer than that) runs ahead of them after the puller: they follow it out of its melee reach, as the references' members
    /// walk 9 to 30 yd behind a tank that fights at its last pack.
    constexpr float DRAWN_BACK_YD = 25.0f;
    constexpr float DRAWN_FOLLOW_YD = 12.0f;
    constexpr float DrawnKeepYd(float walkBackYd) { return walkBackYd > DRAWN_BACK_YD ? DRAWN_BACK_YD : DRAWN_FOLLOW_YD; }

    /// A creature that summons an immobile creature \a firstSec seconds into its fight, drawn last, is brought this far toward the
    /// stand before it does: its run at \a speed until then, and a melee strike's reach from the stand (the references' first
    /// summons stand 2 to 12 yd from it).
    constexpr float SUMMON_STAND_YD = 5.0f;
    constexpr float BroughtYd(float firstSec, float speed) { return firstSec > 0.0f ? firstSec * speed + SUMMON_STAND_YD : 0.0f; }
    /// The stand of a gather whose summoner is drawn at \a summoner: \a stand while it lies within \a reachYd of there, else the
    /// point that far from the summoner on the way to it.
    TC_GAME_API Point SummonerStand(Point stand, Point summoner, float reachYd);
    /// A stand whose tag creatures a member draws moves from \a stand toward \a want by `TAGGED_MOVE_YD` at most: what is summoned appears
    /// `TAGGED_SHORT_YD` or less short of it, a dealer's walk. \a want when it is nearer than that, or farther than both together.
    constexpr float TAGGED_MOVE_YD = 25.0f;
    constexpr float TAGGED_SHORT_YD = 45.0f;
    TC_GAME_API Point TaggedStand(Point stand, Point want);
    /// Whether a creature \a standYd from the stand is of the stand's own pack, which the puller draws last, on its way back: within
    /// \a ownYd, and not nearer than the stand to where the puller comes from by more than `OWN_BEFORE_YD` (\a pullerYd the puller's way
    /// to the creature, \a pullerStandYd to the stand). That one stands on the members' way: it is drawn as the puller passes.
    constexpr float OWN_BEFORE_YD = 10.0f;
    constexpr bool StandOwn(float standYd, float ownYd, float pullerYd, float pullerStandYd)
    {
        return standYd <= ownYd && pullerYd + OWN_BEFORE_YD >= pullerStandYd;
    }
    /// Whether the pack at the stand is drawn last. The pulls of a named route are numbered as its logged party hit them, the pack at a `Party`
    /// stand among them (\a placed: the stand is a `Tank` one with a place): the puller strikes that pack on its way out and runs on with it.
    /// Drawn last it is a pack to walk round on the way out, and nothing holds the creatures that chase the puller on that longer way.
    constexpr bool StandPackLast(bool placed, bool namedRoute) { return placed || !namedRoute; }
    /// Whether the gather's legs keep the order the logged party struck them in although one of the packs at a `Tank` stand's place comes before
    /// others in it: the walk in that order (\a orderYd, over the place and back to it) is no more than this longer than the one that draws those
    /// packs last (\a lastYd). The place lies on the way out then, and the pack left there would hold the members, who follow the puller past it.
    constexpr float IN_ORDER_MORE_YD = 25.0f;
    constexpr bool StandPackInOrder(float orderYd, float lastYd) { return orderYd <= lastYd + IN_ORDER_MORE_YD; }
    /// Whether the leg before the packs at a `Tank` stand's place is drawn after them all the same: the logged party struck it after them (\a pull and
    /// \a ownPull, the last of theirs), and the walk over them to it (\a ownFirstYd) is shorter than the one over it to them (\a ownLastYd). It lies
    /// beyond the place then, and the puller draws it from there.
    constexpr float BEYOND_SAVES_YD = 10.0f;
    constexpr bool DrawnFromPlace(uint32 pull, uint32 ownPull, float ownFirstYd, float ownLastYd)
    {
        return ownPull && pull > ownPull && ownFirstYd + BEYOND_SAVES_YD <= ownLastYd;
    }
    /// The place of a `Tank` stand (`BotPullChain::Stand::Placed`). It is kept while no creature the gather leaves out notices a member there
    /// (\a marginYd: how far the nearest is from it).
    constexpr bool HoldsPlace(float marginYd) { return marginYd >= 0.0f; }
    /// The pack that stands beside the place (\a own) is not drawn from farther than this from it: drawn from afar it comes to the puller,
    /// which then fights it short of the place.
    constexpr float PLACE_DRAW_YD = 12.0f;
    constexpr bool AwaitsPlace(bool placed, bool own, float placeYd) { return placed && own && placeYd > PLACE_DRAW_YD; }
    /// Whether the puller's rotation leaves a creature of that pack alone on the way: its strike would draw the pack as the leg's own does. Once
    /// the creature fights (\a fights) or the draw is over (\a drawing) nothing is left to wait for.
    constexpr bool StrikeAwaitsPlace(bool drawing, bool fights, bool awaitsPlace) { return drawing && !fights && awaitsPlace; }
    /// Whether the puller keeps its pull for the pack it draws next instead of a drawn creature on a member: the way to that pack ends out of its
    /// notice (\a endsFar), the puller is in the pull's range of it in \a reachSec and the taunt is back only in \a tauntSec, after that. Without the
    /// pull it walks into the pack and past what stands behind it. A member with less than KEEP_MEMBER_PCT health (\a memberPct) has the pull first.
    constexpr float KEEP_REACH_SEC = 3.0f;
    constexpr float KEEP_MEMBER_PCT = 60.0f;
    constexpr bool KeepsPull(bool endsFar, float reachSec, float tauntSec, float memberPct)
    {
        return endsFar && reachSec <= KEEP_REACH_SEC && tauntSec > reachSec && memberPct >= KEEP_MEMBER_PCT;
    }
    /// Whether the puller's rotation leaves the global cooldown to the strike that draws the next pack: the strike is ready in \a strikeSec and the
    /// puller in its range in \a reachSec, both before the cooldown of another cast would be over. Spent on a drawn creature, the cooldown carries the
    /// puller past the place the strike reaches from and down into the pack. A puller below KEEP_TANK_PCT health (\a tankPct) strikes on: some strikes heal.
    constexpr float KEEP_DRAW_SEC = 1.0f;
    constexpr float KEEP_TANK_PCT = 60.0f;
    constexpr bool KeepsDraw(float reachSec, float strikeSec, float tankPct)
    {
        return reachSec <= KEEP_DRAW_SEC && strikeSec <= KEEP_DRAW_SEC && tankPct >= KEEP_TANK_PCT;
    }
    /// Whether the puller walks the last \a leftYd to the place it draws the next pack from (0 or less: it is there, or has no draw) without a dash or
    /// leap: nothing is cast during one, which ends among the creatures.
    constexpr float DRAW_NEAR_YD = 10.0f;
    constexpr bool WalksToDraw(float leftYd) { return leftYd > 0.0f && leftYd <= DRAW_NEAR_YD; }
    /// Whether a creature of a later leg that stands in the puller's reach is drawn ahead of its turn. One that plants a creature where it fights
    /// (\a summons, its first \a summonSec after it was drawn, 0: not known) only when the puller stands before that (\a standSec): drawn
    /// sooner it plants it on the way, out of the party's reach at the stand.
    constexpr bool DrawnAhead(bool summons, float summonSec, float standSec) { return !summons || standSec <= summonSec; }
    /// Whether the puller brings the gather it drew to the place \a placeYd away. One that broke off its draw (\a stopped: its health, the
    /// gather's bound) goes only to a near one.
    constexpr float PLACE_NEAR_YD = 25.0f;
    /// A gather cut down to a part keeps the place only when one of its creatures stands near it (\a nearestYd): the packs left out are on the
    /// way there else.
    constexpr bool KeepsPlace(bool trimmed, float nearestYd) { return !trimmed || nearestYd <= PLACE_NEAR_YD; }
    constexpr bool GoesToPlace(bool placed, bool stopped, float placeYd, float marginYd)
    {
        return placed && HoldsPlace(marginYd) && (!stopped || placeYd <= PLACE_NEAR_YD);
    }
    /// Where the puller meets the gather it drew. The pack trails it by tens of yards and walks slower than it does: turned back to the pack, both
    /// close the gap, while a puller that stands leaves the whole of it to the creatures.
    struct Comer
    {
        Point At;
        float Speed = 0.0f;         // 0: it does not come
    };
    constexpr float MEET_NEAR_YD = 8.0f;        // a creature this near the puller is at it
    constexpr float MEET_SHARE = 0.8f;          // the pack has closed with this share of it there
    constexpr float MEET_STEP_YD = 4.0f;        // the puller's ways toward each creature are looked at in these steps
    constexpr float MEET_WALK_YD = 35.0f;       // the longest way back
    constexpr float MEET_PLACE_YD = 30.0f;      // how far from the place of the stand
    constexpr float MEET_SAVES_SEC = 1.0f;      // less than this is not worth the turn
    constexpr float MEET_PLACE_SEC = 0.1f;      // what a yard from the place counts, in seconds: a turn back off it has to save that much more
    constexpr float MEET_NEVER_SEC = 60.0f;     // what a creature that does not come counts
    /// The seconds until `MEET_SHARE` of \a pack is within `MEET_NEAR_YD` of \a spot.
    TC_GAME_API float ClosesSec(Point spot, std::vector<Comer> const& pack);
    struct MeetSpot
    {
        Point At;
        float Sec = 0.0f;           // until the pack has closed on the puller there, its walk included
        float WalkYd = 0.0f;
        float LateSec = 0.0f;       // how long the puller fights there before every member is beside it (`PartyLateSec`)
    };
    /// A member this near the puller is with it: the healer reaches both, and what strikes the member is in the puller's reach.
    constexpr float MEET_PARTY_YD = 25.0f;
    constexpr float MEET_PARTY_MAX_SEC = 5.0f;  // one that is far off counts no more than this
    /// How long after the puller, \a walkSec from \a spot, the last of \a members comes within `MEET_PARTY_YD` of the spot.
    TC_GAME_API float PartyLateSec(Point spot, float walkSec, std::vector<Comer> const& members);
    /// The spots on the ways from \a from toward the creatures of \a pack and the \a members where the puller, \a speed its run speed, has the pack at
    /// it and its party beside it at least `MEET_SAVES_SEC` sooner than at \a place, the best first. None for a pack that comes to the place with the
    /// puller and a party that is there.
    TC_GAME_API std::vector<MeetSpot> MeetSpots(Point from, Point place, float speed, std::vector<Comer> const& pack, std::vector<Comer> const& members = {});
    /// Whether a pack may be met at a spot a patrol first comes to at \a patrolSec (negative: none before the fight there ends). One it comes to
    /// joins the fight, or drives the puller off the spot with the whole pack behind it.
    constexpr bool MeetsClear(float patrolSec) { return patrolSec < 0.0f; }

    /// The puller's walk from \a from over the packs of \a stops (`GatherPacks`) to the last of them before \a stand, in yards: it draws
    /// each from \a drawYd off, and walks on to the next from there.
    constexpr float DRAW_FROM_YD = 16.0f;
    TC_GAME_API float DrawWalkYd(Point from, std::vector<Stop> const& stops, float linkYd, Point stand, float drawYd = DRAW_FROM_YD);
    /// The puller's pace over a gather's walk beside its run speed, its dashes counted.
    constexpr float DRAW_PACE = 1.5f;
    /// The seconds until the puller at \a from comes within `MEMBERS_CLOSE_YD` of \a stand over the creatures of \a left, in their order,
    /// each drawn from \a drawYd off, \a speed its run speed. The last creatures of a gather are drawn from range.
    constexpr float DRAW_LAST_YD = 30.0f;
    TC_GAME_API float DrawSec(Point from, std::vector<Point> const& left, Point stand, float speed, float drawYd = DRAW_LAST_YD);
    /// The time a drawing puller takes until its pack stands over what `DrawSec` gives, which the members go by to be there in time: it turns, strikes,
    /// goes round what it leaves out and lets the last creatures come up. Measured over the draws of recorded gathers, the waits for a hazard apart.
    constexpr float DRAW_TAKES = 2.4f;
    /// The seconds the members count on until the puller is at the stand: \a drawSec over the creatures left, or fewer. It draws what it
    /// passes within reach, and ends the gather at any creature when its health falls (`StopsDraw`): with some left it may be on its way
    /// straight to the stand (\a directSec) `DRAW_NEAR_SEC` from now.
    constexpr float DRAW_NEAR_SEC = 2.0f;
    constexpr float StandSec(float drawSec, float directSec)
    {
        return directSec + DRAW_NEAR_SEC < drawSec ? directSec + DRAW_NEAR_SEC : drawSec;
    }

    /// Whether the puller at \a healthPct stops drawing a gather. With the creature that summons left to draw, \a summonerYd away (negative:
    /// there is none), it draws that one next, down to `STOP_LAST_PCT`: left out, the creature walks into the stand on its patrol all the
    /// same, after the party spent its cooldowns on the rest.
    constexpr float STOP_PCT = 45.0f;
    constexpr float STOP_LAST_PCT = 25.0f;
    constexpr float STOP_LAST_YD = 60.0f;
    constexpr bool StopsDraw(float healthPct, float summonerYd)
    {
        return healthPct < (summonerYd >= 0.0f && summonerYd <= STOP_LAST_YD ? STOP_LAST_PCT : STOP_PCT);
    }
    /// Whether that ends the draw now: the health has been below `STOP_PCT` for \a lowMs. Two hits of a pack on the run take half of it, and the
    /// puller's own heals and the healer's answer them; health that does not come back in `STOP_HOLD_MS`, or stays below `STOP_LAST_PCT` past
    /// `STOP_LAST_HOLD_MS`, does: blows that land together take that much in one tick, and the heals under way bring it back in the next ones.
    constexpr uint32 STOP_HOLD_MS = 1500;
    constexpr uint32 STOP_LAST_HOLD_MS = 600;
    constexpr bool EndsDraw(float healthPct, float summonerYd, uint32 lowMs)
    {
        return StopsDraw(healthPct, summonerYd) && lowMs >= (healthPct < STOP_LAST_PCT ? STOP_LAST_HOLD_MS : STOP_HOLD_MS);
    }
    /// Where its healer reaches it, low health ends the draw of a gather's puller only when nothing brings it back. It walks on through a dip that is
    /// answered within `STOP_HOLD_MS`: of the pack that runs behind it fewer creatures strike than of one it stands in. From then on it stands
    /// with what it drew (`BotPullJail::Wait::Health`) while its heals, its defensives and the healer answer and the party strikes the pack, and the
    /// draw goes on from `HEALTH_ON_PCT`. Health that stays below `STOP_PCT` for `HEALTH_WAIT_MS` ends the draw.
    constexpr float HEALTH_ON_PCT = 70.0f;
    constexpr uint32 HEALTH_WAIT_MS = 8000;
    constexpr uint32 HEALTH_WAITS_MS = 3 * HEALTH_WAIT_MS;  // all such waits of one gather
    struct HealthView
    {
        bool Draws = false;         // it has some left to draw
        bool Reached = false;       // its healer reaches it, or nothing fights it (`HealsBeforeDraw`), and no patrol comes by
        bool Waiting = false;       // it stands already
        float HealthPct = 100.0f;
        float SummonerYd = -1.0f;   // `StopsDraw`
        uint32 LowMs = 0;           // its health has been below `STOP_PCT` this long
        uint32 WaitMs = 0;          // this wait
        uint32 WaitsMs = 0;         // the gather's ended ones
    };
    constexpr bool WaitsForHealth(HealthView const& view)
    {
        if (!view.Draws || !view.Reached || view.WaitsMs + view.WaitMs >= HEALTH_WAITS_MS)
            return false;
        return view.Waiting ? view.HealthPct < HEALTH_ON_PCT && view.WaitMs < HEALTH_WAIT_MS : StopsDraw(view.HealthPct, view.SummonerYd) && view.LowMs >= STOP_HOLD_MS;
    }
    /// Whether the draw of a puller that \a stands with its pack for whatever wait, or could for its health, ends: `EndsDraw` for any other.
    constexpr bool EndsDrawStanding(bool stands, float healthPct, float summonerYd, uint32 lowMs)
    {
        return stands ? StopsDraw(healthPct, summonerYd) && lowMs >= HEALTH_WAIT_MS : EndsDraw(healthPct, summonerYd, lowMs);
    }

    /// Whether low health ends nothing yet: the puller has drawn nobody of its gather (\a drew) and is out of combat (\a fights). What it still loses is
    /// what the last fight left on it (Stagger, a bleed), and its heals and the healer answer that on the walk.
    constexpr bool HealsBeforeDraw(bool drew, bool fights) { return !drew && !fights; }
    /// It stands for its health (`WaitsForHealth`) only where the next step is the draw: with \a nextYd to the next creature.
    constexpr float HEAL_NEAR_YD = 45.0f;
    constexpr bool HealsHere(float nextYd) { return nextYd <= HEAL_NEAR_YD; }

    /// Whether the puller stops drawing because \a joined creatures that are no part of the gather fight along: \a chance, of a death in the fight of
    /// all that fights and the \a undrawn creatures still to draw, is past \a limit. Drawing nobody more is all it can still do about them.
    /// A gather begun at a chance \a begunAt near or past the limit ends only when what joined adds JOINED_ADDS to it: the party took the rest already.
    /// Joined creatures of less than JOINED_SHARE of the gather's health (\a healthShare, both as they stand) never do: a stray creature, or the last ones
    /// of the fight before it that came along, change little of a gather the guide plans, and a gather in parts loses its stand and the haste.
    /// A \a patrol does whatever its share: it is a pack of its own that no plan of the gather holds. Before anything of the gather is drawn (\a drew) it
    /// of JOINED_SHARE does at any chance: the party fights it where it is and draws the gather after it. A nearly dead one of the pull before comes along.
    constexpr double JOINED_SHARE = 0.25;
    constexpr double JOINED_ADDS = 0.10;
    constexpr bool StopsForJoined(std::size_t joined, std::size_t undrawn, double healthShare, double chance, double limit, bool patrol = false, bool drew = true,
        double begunAt = 0.0)
    {
        return joined > 0 && undrawn > 0 && (patrol || healthShare >= JOINED_SHARE)
            && ((patrol && !drew && healthShare >= JOINED_SHARE) || (chance > limit && chance >= begunAt + JOINED_ADDS));
    }
    /// Whether a pull that is the whole of its chain is a gather too: the guide marks a place for the party (\a partyStand) that lies farther from
    /// its nearest creature (\a nearestYd) than \a ownYd, the reach of a pack that stands at the place. The puller brings it there; walked to
    /// as any pull, it would be fought where it stands. One that fights the party already (\a fights) stays where it is fought.
    constexpr bool BringsToPlace(bool partyStand, std::size_t living, bool fights, float nearestYd, float ownYd)
    {
        return partyStand && living > 0 && !fights && nearestYd > ownYd;
    }
    /// Whether that ends the gather where the puller stands, to be decided again beside what joined: nothing of it is drawn yet (\a drew), and
    /// the walk to its stand leads through the packs it leaves out.
    constexpr bool JoinedEndsGather(bool stops, bool drew) { return stops && !drew; }
    /// Whether a gather that \a ends on the walk to its first creature, its time spent or the puller's health low, is decided again from where the
    /// puller stands: nothing of it is drawn (\a drew), so its packs still stand as the route gathers them. After WALKS_MAX walks its packs are
    /// pulled one by one.
    constexpr uint32 WALKS_MAX = 3;
    constexpr bool WalksAgain(bool ends, bool drew, uint32 walks) { return ends && !drew && walks < WALKS_MAX; }

    /// Whether the puller's own pet stays with it: while it draws a gather and brings it to the stand (\a gathers, \a stands: not there yet). A pet
    /// beside a drawn creature runs with it past packs the puller keeps clear of, and they turn on it.
    constexpr bool PetStaysWithPuller(bool gathers, bool stands, bool puller) { return gathers && !stands && puller; }

    /// Whether the puller stands where it is instead of bringing the pack back: no clear way was \a found where the way is planned (\a routed), and the
    /// straight walk \a wakes a creature that is no part of the gather.
    constexpr bool StandsShort(bool routed, bool found, bool wakes) { return routed && !found && wakes; }

    /// Whether the puller goes after a creature of a drawn pack that did not join. Not at the last pack of a gather fought where the puller
    /// draws it (\a tankStand) when the creature walks a path of its own (\a walks) and has left the pack, \a yd from the puller: following it
    /// moves the fight along that path. It comes back, or is the next pull.
    constexpr float STRAGGLER_LEFT_YD = 15.0f;
    constexpr bool FollowsStraggler(bool tankStand, bool lastPack, bool walks, float yd)
    {
        return !tankStand || !lastPack || !walks || yd <= STRAGGLER_LEFT_YD;
    }

    /// Whether \a stand lies inside one of the disks of \a waiting.
    TC_GAME_API bool StandsIn(Point stand, std::vector<Threat> const& waiting);

    /// Whether the puller leaves the place where it drew its last pack for a stand \a spotYd away: a creature no part of the gather waits too
    /// near that place (\a hereClear false) for the party to fight there, and a clear one was \a found.
    constexpr float STAND_LEAVE_MIN_YD = 2.0f;
    constexpr bool LeavesDrawPlace(bool hereClear, bool found, float spotYd)
    {
        return !hereClear && found && spotYd > STAND_LEAVE_MIN_YD;
    }

    /// How near its stand the puller's walk back ends: a stand \a moved off a waiting creature is walked to, since each yard short of it is one
    /// nearer to that creature.
    /// So is the stand of a gather that brings a boss along: its casters stop at their range of the puller, out of the party's when it stops short.
    constexpr float RegroupYd(bool moved, float regroupYd) { return moved ? STAND_LEAVE_MIN_YD : regroupYd; }

    /// Whether a gather whose stand has \a begun goes on closing its pack while the puller is off the wait point: it kites or takes shelter with
    /// the pack, and the stand's bound runs there too. The next pull is asked for that much sooner, beside a fight with more health left; above
    /// SOONER_KEY_MAX that raises the chance of a death, and the stand waits for the puller to come back. A pack carried to a boss
    /// (\a carry) closes at its stand, until the pack's time to close is \a spent: the boss waits for that stand's end.
    constexpr unsigned SOONER_KEY_MAX = 21;
    constexpr bool StandRunsAway(bool begun, bool spent, bool carry, unsigned keyLevel)
    {
        return begun && (carry ? spent : keyLevel && keyLevel <= SOONER_KEY_MAX);
    }

    /// Whether a gather is one pack of several creatures (\a members beside its first) that the puller fetches alone to the party's stand (\a party).
    /// It runs into that pack before it draws it (\a yd to its creature): drawn from afar, the puller waits for the pack where it stands, on the way that
    /// the patrols beside it were timed for. Its pull is kept for the pack's casters on the way back (`PullsTrailing`).
    constexpr float FETCH_NEAR_YD = 20.0f;
    constexpr bool FetchesPack(bool keystone, bool party, std::size_t legs, std::size_t members) { return keystone && party && legs == 1 && members > 0; }
    constexpr bool DrawsFrom(bool fetches, float yd) { return !fetches || yd <= FETCH_NEAR_YD; }
    /// How far from the creature the way to a draw may end for the puller's taunt of \a tauntYd: not farther than it draws from (`DrawsFrom`), or it
    /// stands there and draws nothing.
    constexpr float FETCH_SLACK_YD = 2.0f;
    constexpr float DrawEndYd(bool fetches, float tauntYd) { return fetches && tauntYd > FETCH_NEAR_YD - FETCH_SLACK_YD ? FETCH_NEAR_YD - FETCH_SLACK_YD : tauntYd; }

    /// Whether the puller draws a creature as it comes past it and not from range: it stands alone or with its pack round it (\a together, each within
    /// BESIDE_PACK_YD), and another pack of the gather waits \a nextYd behind it, \a turnDeg off the way to it. Drawn from range the creatures come back
    /// toward the puller, stand for their first casts on the way they came, and follow it to the stand that much later. Where the way turns off at the
    /// creature the walk up to it is walked back again: that one is drawn from range.
    constexpr float BESIDE_PACK_YD = 10.0f;
    constexpr float BESIDE_NEXT_YD = 30.0f;
    constexpr float BESIDE_TURN_DEG = 40.0f;
    constexpr bool DrawsBeside(bool together, float nextYd, float turnDeg) { return together && nextYd >= BESIDE_NEXT_YD && turnDeg <= BESIDE_TURN_DEG; }

    /// Whether the puller of a drawn pack pulls a caster of it to itself on the walk to the stand: the creature stands for its cast (\a casts)
    /// TRAIL_PULL_YD or more behind (\a yd). Left to its casts it falls out of the pull's range and comes to the stand half a minute after
    /// the pack, in reach of the patrols and of the packs beside the way.
    constexpr float TRAIL_PULL_YD = 12.0f;
    constexpr bool PullsTrailing(bool casts, float yd) { return casts && yd >= TRAIL_PULL_YD; }

    /// A caster fighting the party as the tank's pull and its walk rank it: what its dearest cast costs (in a member's health,
    /// `BotKickPlan::CastCost`) and how far off it stands.
    struct FarCaster { float Cost = 0.0f; float Yd = 0.0f; };

    /// Whether a cast of \a cost is one the party cannot let through (`BotKickPlan::GRAVE_COST`).
    constexpr float FAR_GRAVE_COST = 0.8f;
    constexpr bool GraveCaster(float cost) { return cost >= FAR_GRAVE_COST; }

    /// Whether the tank's pull goes to \a a before \a b: the caster whose cast costs more (in whole grave casts), then the farther one.
    constexpr bool PulledBefore(FarCaster const& a, FarCaster const& b)
    {
        int const costA = int(a.Cost / FAR_GRAVE_COST), costB = int(b.Cost / FAR_GRAVE_COST);
        return costA != costB ? costA > costB : a.Yd > b.Yd;
    }

    /// Whether the tank walks its pack to \a a before \a b: to the caster of a grave cast first, then to the nearer one.
    constexpr bool WalkedToBefore(FarCaster const& a, FarCaster const& b)
    {
        return GraveCaster(a.Cost) != GraveCaster(b.Cost) ? GraveCaster(a.Cost) : a.Yd < b.Yd;
    }

    /// How far the tank walks its pack to a caster that stands off: \a usualYd, to the caster of a grave cast its whole cast range. Left there
    /// it goes on casting, out of every member's reach.
    constexpr float FAR_CASTER_YD = 50.0f;
    constexpr float CasterWalkYd(float cost, float usualYd) { return GraveCaster(cost) ? FAR_CASTER_YD : usualYd; }

    /// Whether a caster stands off the stand of a gather: the tank holds the pack there (\a stand) and it stands still BRING_YD or more away. An
    /// interrupt of any of its casts brings it in, so its kicker walks to it as to a grave cast.
    constexpr float BRING_YD = 20.0f;
    constexpr bool BroughtIn(bool stand, bool still, float tankYd) { return stand && still && tankYd >= BRING_YD && tankYd <= FAR_CASTER_YD; }

    /// How far from the creature it fetches to a fight the puller turns back, for the time the hazard leaves it: where its pull of \a rangeYd
    /// reaches the creature. Above SOONER_KEY_MAX the whole way is counted, and the pull waits for the next calm.
    constexpr float FetchReachYd(unsigned keyLevel, float rangeYd)
    {
        return keyLevel && keyLevel <= SOONER_KEY_MAX && rangeYd > 0.0f ? rangeYd : 0.0f;
    }

    /// The fewest living creatures whose fight stays where it is while one more pack is drawn to it, and the farthest that pack stands (yards).
    inline constexpr unsigned STAYS_CREATURES = 6;
    inline constexpr float STAYS_YD = 50.0f;

    /// Whether a gather on its way through its chain only adds one near pack to the fight it is in: \a fighting creatures of any pull live, every creature
    /// still to draw is of the route pull brought there (\a onePull) and the farthest stands \a farYd away. The puller then draws it and holds
    /// its place: a stand at the place of the last draw takes the whole fight there, off the members' ground areas and out of their sight. A
    /// chain with a stand of its own (\a ownStand) is fought at that.
    constexpr bool FightStays(unsigned fighting, bool onePull, float farYd, bool ownStand)
    {
        return fighting >= STAYS_CREATURES && onePull && farYd <= STAYS_YD && !ownStand;
    }

    /// Whether the pull of one pack is drawn as a gather: a route pull (no \a boss) the puller brings to a fight that still lives, when no gather
    /// of more than the committed pack is made (\a gathersMore; one that `FightStays` holds is none).
    constexpr bool BringsToFight(bool gathersMore, bool overlap, bool boss, bool fightLives)
    {
        return !gathersMore && overlap && !boss && fightLives;
    }

    /// A member is dead or the puller's health \a tankPct is one its gather stops at.
    constexpr bool BossLimit(bool dead, float tankPct) { return dead || tankPct < STOP_PCT; }

    /// How the walk of the puller to a boss it brings to a fight goes on: \a bossFights, the boss fights the party; \a met, a creature
    /// of the map that is no part of that fight does; \a limit, the party's health lets no boss be pulled (`BossLimit`); \a summoned, a summoner of
    /// that fight outlived the time it was projected to be dead by and has summoned what is killed first: the boss waits for both.
    enum class BossWalk : uint8 { Goes, Opened, Met, Limit, Summoned };
    constexpr BossWalk BossWalkOf(bool bossFights, bool met, bool limit, bool summoned)
    {
        return bossFights ? BossWalk::Opened : met ? BossWalk::Met : limit ? BossWalk::Limit : summoned ? BossWalk::Summoned : BossWalk::Goes;
    }

    /// \a threats with those that overlap joined to the smallest disk holding both, until none overlap: a rim point of one would
    /// lie in the next.
    TC_GAME_API std::vector<Threat> Joined(std::vector<Threat> threats);

    /// One way round.
    struct Plan
    {
        std::vector<Point> Waypoints;   // walked in order before the approach to the destination (empty: the straight walk is clear)
        float Length = 0.0f;            // the walk from the start through the waypoints to the destination
        bool Blocked = false;           // no way round: a threat's disk holds the destination or a waypoint, or the walk winds too long
        int32 Blocker = -1;             // the threat that blocks it (index into the threats)
        int32 Side = 0;                 // +1 counter-clockwise round the first threat, -1 clockwise, 0 straight
    };

    /// The ways from \a from to \a to round \a threats: the straight walk when no disk is on it, else one plan per side of the
    /// first threat (each later threat on the way is gone round on its shorter side), the shorter unblocked plan first. Each
    /// waypoint is a rim point of the threat's disk every 30 degrees, a yard outside it. At most \a maxWaypoints per plan.
    TC_GAME_API std::vector<Plan> Plans(Point from, Point to, std::vector<Threat> const& threats, uint32 maxWaypoints = 12);

    /// Whether the tank's own walk is tried for the place a pull is held at, after the places at the pack: for a stand at the pack too, once none
    /// there is clear of a creature that waits and is no part of the pull. A patrol that only comes near later is timed instead.
    constexpr bool HoldsOnWalked(bool found, bool atPack, bool patrolOnly) { return !found && atPack && !patrolOnly; }

    /// \a threats as the walk from \a from to \a to can keep out of them: a disk that holds \a from ends short of it (outside the
    /// creature's own aggro radius, \a aggro, the walk may come a few yards nearer, inside it no nearer), and one that holds \a to
    /// ends short of it as well, but no nearer the creature than that radius.
    TC_GAME_API std::vector<Threat> Eased(std::vector<Threat> threats, std::vector<float> const& aggro, Point from, Point to);
    /// The disks \a spareYd wider, but never over \a from or \a to: a way searched round them keeps the spare from \a threats everywhere,
    /// also from one it starts beside.
    std::vector<Threat> Spared(std::vector<Threat> threats, float spareYd, Point from, Point to);

    /// The floor under a point of a searched way: its height and the ground's own mark (a navmesh polygon).
    struct Floor
    {
        float Z = 0.0f;
        uint64 Ref = 0;
    };
    /// Whether the floor leads from \a from (on \a at) straight to \a to; \a end receives the floor there.
    using FloorStep = std::function<bool(Point from, Floor const& at, Point to, Floor& end)>;

    /// What is left of a way's margin where the pathfinder's walk strays from the searched line.
    constexpr float KeptMargin(float marginYd) { return marginYd / 2.0f; }

    /// The \a drawn creatures ahead of the puller run to it and are behind it a moment later: it goes round them where there is room, but they close
    /// no way, and a way round them this much longer than the one past them costs more strikes in the back than walking by them does.
    constexpr float DRAWN_ROUND_YD = 20.0f;
    /// Whether the puller looks for the way past them: it has none round them (\a found), or one much longer (\a roundYd) than the straight line.
    constexpr bool LooksPastDrawn(bool found, std::size_t drawn, float roundYd, float straightYd)
    {
        return drawn > 0 && (!found || roundYd > straightYd + DRAWN_ROUND_YD);
    }
    /// Whether it takes that way (\a pastFound, \a pastYd).
    constexpr bool WalksPastDrawn(bool found, float roundYd, bool pastFound, float pastYd)
    {
        return pastFound && (!found || roundYd > pastYd + DRAWN_ROUND_YD);
    }

    /// Whether the way of a leg leads the drawn pack across a patrol's walk to save nothing: it is this much longer than the straight line, and the
    /// patrol comes nearer than its reach on it (\a clearYd below 0). The puller waits for the patrol where it is, or walks another leg first.
    constexpr bool RoundPastPatrol(bool drawn, float wayYd, float straightYd, float clearYd)
    {
        return drawn && wayYd > straightYd + DRAWN_ROUND_YD && clearYd < 0.0f;
    }

    /// A patrol the way of a leg meets this soon is gone round; one met later is looked at again on the way.
    constexpr float TIMED_LOOK_SEC = 12.0f;
    /// How long before and after the meeting the patrol's places are gone round, and in what steps.
    constexpr float TIMED_BEFORE_SEC = 2.0f;
    constexpr float TIMED_AFTER_SEC = 4.0f;
    constexpr float TIMED_STEP_SEC = 2.0f;
    /// Whether the puller takes a way round the places of a patrol at the seconds it would meet it: the way passes it farther off (\a clearYd past its
    /// reach, \a nowClearYd on the way it walks) and is not much longer. It does not wait for the patrol, which costs the strikes of all that is drawn.
    constexpr bool TakesTimedRound(float clearYd, float nowClearYd, float wayYd, float nowWayYd)
    {
        return nowClearYd < 0.0f && clearYd >= std::min(0.0f, nowClearYd + 2.0f) && clearYd > nowClearYd && wayYd <= nowWayYd + DRAWN_ROUND_YD;
    }

    /// Whether a leg is left while drawn creatures fight the puller: the best way to it brings the puller this far into the reach of a patrol that is no part
    /// of the pull (\a clearYd below 0). The patrol would join the whole fight; the leg's own pack is drawn once it has gone by, or with the next pull.
    constexpr bool ShutByPatrol(bool drawn, float clearYd)
    {
        constexpr float INSIDE_YD = 2.0f;       // the margin the reach is read with: up to it the patrol does not notice the puller
        return drawn && clearYd < -INSIDE_YD;
    }

    /// Whether the puller leads the drawn pack round the whole walk of a patrol that is no part of the pull: its way enters the patrol's notice range
    /// somewhere on that walk (\a crosses), and the one that stays off it (\a found) is not much longer. The pack and the party trail the puller for many
    /// seconds, so a way that only misses the patrol itself still brings them, and all that strikes round them, to it.
    constexpr bool KeepsOffWalk(bool crosses, bool found, float wayYd, float nowWayYd)
    {
        return crosses && found && wayYd <= nowWayYd + DRAWN_ROUND_YD;
    }

    /// Whether a later pack of the gather whose way stays off the patrol's walk is drawn before the next one, whose way leads through it: the walk over it
    /// (\a overYd) is not much longer than the straight one (\a straightYd).
    constexpr float OFF_WALK_OVER_YD = 40.0f;
    constexpr bool OffWalkFirst(float overYd, float straightYd) { return overYd <= straightYd + OFF_WALK_OVER_YD; }

    /// Whether the creature of a leg has walked out of the puller's taunt (\a reachYd, 0: it is not ready) since the way to the draw was planned: the
    /// puller goes after it, and where no way leads there it waits for the creature's walk to bring it back.
    constexpr bool WalkedOff(float yd, float reachYd) { return reachYd > 0.0f && yd > reachYd; }
    /// How long the puller stays at the draw's place: the bound \a inReachMs of a creature within its reach that does not come, longer for one that
    /// walked off: a pacing creature stands at the far end of its walk and comes back, and a pull of its own costs far more.
    constexpr unsigned WALKED_OFF_MS = 12000;
    constexpr unsigned AtDrawMs(bool walkedOff, unsigned inReachMs) { return walkedOff && inReachMs < WALKED_OFF_MS ? WALKED_OFF_MS : inReachMs; }

    /// Whether the puller goes to the place of its leg's creature instead of chasing it: a chase moves only a chaser whose victim the creature is
    /// (\a attacks), and the victim of a puller that takes a loose creature back from its walk is that one.
    constexpr bool WalksToPlace(bool attacks) { return !attacks; }

    /// Whether a failed search round the creatures asks once more what the least margin alone allows: it names nobody its cheapest way wakes
    /// (\a wakesNobody), and no walk it tried came to a creature (\a cameTo).
    constexpr bool TriesFree(bool wakesNobody, bool cameTo) { return wakesNobody && !cameTo; }

    /// Whether a waiting pack that closes every way to a leg's creature keeps the puller standing for good: nothing drawn fights (\a fights), no other
    /// leg can be walked first (\a anotherLeg), and the gather is not the one that draws that pack (\a carries).
    constexpr bool ShutByCarry(bool gather, bool fights, bool anotherLeg, bool carries)
    {
        return gather && !fights && !anotherLeg && !carries;
    }

    /// What the puller does about the creatures that close every way to a leg's creature.
    enum class ClosedWay : uint8
    {
        DrawFirst,      // the first one on the way is the pull's own: it is drawn before the leg
        TakeAlong,      // they join the gather and are drawn before the leg
        Defer,          // the drawn pack fights: another leg is walked first
        Hold,           // it fights, no other leg is left, and one of them walks: the puller waits for it within the leg's bound
        Leave,          // it fights and they stand: the leg is left to the next pull at once
        PullFirst,      // nobody fights yet: they are a pull of their own before this one
    };

    constexpr ClosedWay AtClosedWay(bool ownFirst, bool gather, bool joins, bool fights, bool otherLeg, bool roams)
    {
        return ownFirst ? ClosedWay::DrawFirst : gather && joins ? ClosedWay::TakeAlong : !gather || !fights ? ClosedWay::PullFirst
            : otherLeg ? ClosedWay::Defer : roams ? ClosedWay::Hold : ClosedWay::Leave;
    }

    struct RoundConfig
    {
        float CellYd = 3.0f;            // the grid the way is searched on
        float MarginYd = 45.0f;         // how far past the box round both ends it may lead
        float MaxStretch = 2.0f;        // a way longer than this many times the straight line and SlackYd is none
        float SlackYd = 40.0f;
        float InsideCost = 0.0f;        // 0: no disk is entered; else what a yard inside one costs beside a yard outside
        uint32 MaxSteps = 3400;         // floor steps of one search: the longest ways between two pulls take fewer, a search that asks more finds none
        /// The most cells between two waypoints (0: any). Each longer leg is tested from its start again, so the test of an open way
        /// grows with the square of its length; a limit adds a waypoint on the line.
        uint32 MaxLegCells = 0;
        float ReachYd = 0.0f;           // the way ends this near the destination, where \a sees holds; 0: at it
        std::function<bool(Point at, Floor const& floor)> Sees = {};   // whether the destination is seen from there (unset: it is)
        /// Whether the pathfinder's own walk between two waypoints keeps clear (unset: it does). Where it does not, a nearer waypoint is
        /// taken: the shorter a leg, the less its walk bends.
        std::function<bool(Point from, Floor const& at, Point to, Floor const& end)> Walks = {};
        /// The drops the way may lead over. Its waypoints then hold the edge and the landing, one after the other.
        std::vector<Drop> Drops = {};
    };

    struct RoundWay
    {
        bool Found = false;
        std::vector<WalkPoint> Waypoints;   // before the destination; empty: straight
        float Length = 0.0f;
        std::vector<uint32> Entered;        // the threats whose disks it enters (InsideCost), in walk order
        uint32 Steps = 0;                   // how often the floor was asked
    };

    /// The shortest way over the floor from \a from to \a to round every threat's disk, searched on a grid: gaps between several
    /// disks and bends of the floor are found, which the rim points of `Plans` miss. The floor is asked only for the step the search
    /// takes next. With `ReachYd` the last waypoint is the place the way ends at.
    TC_GAME_API RoundWay Round(Point from, float fromZ, Point to, std::vector<Threat> const& threats, FloorStep const& step, RoundConfig const& config = {});
}

#endif // TRINITYCORE_BOT_PULL_APPROACH_H
