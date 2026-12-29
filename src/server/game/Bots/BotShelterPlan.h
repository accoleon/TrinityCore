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

#ifndef TRINITYCORE_BOT_SHELTER_PLAN_H
#define TRINITYCORE_BOT_SHELTER_PLAN_H

#include "BotHazardMgr.h"
#include "Define.h"
#include "InstanceBotInfo.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

/// The shelter lane's choice of a member's spot (`BotShelterOrders`), on plain values so it is tested offline.
///
/// Avoiding a ground hazard outranks shelter: a spot lies out of every hazard shape and the walk to it enters none. A
/// member takes a hazard-free part of its shelter, else another shelter it reaches before the instance hazard ends, else it
/// waits outside the ground hazard. The clearances stand in one order, so the hazard escape
/// (`BotAI::UpdateCombatHazardAvoidance`) and the shelter order never move a member against each other:
/// `COMBAT_TRIGGER_MARGIN` (an escape starts) < `WALK_CLEARANCE_YD` (a shelter walk stays outside) <
/// `COMBAT_RELEASE_MARGIN` (an escape ends) < `KEEP_CLEARANCE_YD` (a given spot stands) < `SPOT_CLEARANCE_YD` (a spot is
/// chosen).
namespace BotShelterPlan
{
    /// A member this near the point it was given stands on it: the order that walks it there and the posture that holds it there read the same
    /// distance, or one stops the walk the other goes on issuing.
    constexpr float ON_SPOT_YD = 0.75f;
    /// A member that fights nothing and is inside already, or waits outside the hazard, stops this near.
    constexpr float NEAR_SPOT_YD = 2.0f;
    /// Whether the walk to a shelter is over. \a there: inside the shelter, or at the place of its wait. \a yd: to the point it walks to.
    constexpr bool Settled(bool fighting, bool there, bool hasLeg, float yd)
    {
        return fighting ? yd <= ON_SPOT_YD : there && !hasLeg && yd <= NEAR_SPOT_YD;
    }

    constexpr float WALK_CLEARANCE_YD = 1.1f;
    constexpr float KEEP_CLEARANCE_YD = 1.75f;
    constexpr float SPOT_CLEARANCE_YD = BotHazard::COMBAT_SPOT_CLEARANCE;
    static_assert(BotHazard::COMBAT_TRIGGER_MARGIN < WALK_CLEARANCE_YD && WALK_CLEARANCE_YD < BotHazard::COMBAT_RELEASE_MARGIN
        && BotHazard::COMBAT_RELEASE_MARGIN < KEEP_CLEARANCE_YD && KEEP_CLEARANCE_YD < SPOT_CLEARANCE_YD);
    /// A chosen spot lies this far inside its shelter's rim.
    constexpr float SPOT_RIM_YD = 0.5f;
    /// A member's place in the ring lies this far inside the rim: a fighting member stops up to 1 yd from its spot.
    constexpr float MEMBER_RIM_YD = 1.25f;
    /// A member's place to strike from reaches its target by this much more than it needs, for the same yard.
    constexpr float STRIKE_SPARE_YD = 1.0f;
    /// Members on the ring round the tank's spot: neighbours stand out of a 4 yd area centred on one of them.
    constexpr float RING_YD = 4.8f;
    constexpr uint32 RING_SLOTS = 5;
    /// A waypoint round a hazard is passed within this.
    constexpr float LEG_REACHED_YD = 2.0f;

    using Point = std::pair<float, float>;
    /// The walked path between two points and its length; false when there is none.
    using Walk = std::function<bool(Point from, Point to, std::vector<Point>& points, float& yd)>;

    /// Whether (x, y) lies inside \a e shrunk by \a marginYd on each radius (a negative margin grows it).
    inline bool InEllipse(BotShelterEllipse const& e, float x, float y, float marginYd)
    {
        float const rx = std::max(0.5f, e.RadiusX - marginYd);
        float const ry = std::max(0.5f, e.RadiusY - marginYd);
        float const dx = (x - e.X) / rx;
        float const dy = (y - e.Y) / ry;
        return dx * dx + dy * dy <= 1.0f;
    }

    /// The first of \a shelters (x, y) lies inside of by \a marginYd, -1 when it lies in none.
    inline int32 ShelterAt(std::vector<BotShelterEllipse> const& shelters, float x, float y, float marginYd)
    {
        for (std::size_t i = 0; i < shelters.size(); ++i)
            if (InEllipse(shelters[i], x, y, marginYd))
                return int32(i);
        return -1;
    }

    /// Drops the shelters nobody has opened yet (`BotShelterEllipse::Opener`), but those \a opens says the party is about to.
    template <typename Opens>
    void KeepOpened(std::vector<BotShelterEllipse>& shelters, Opens opens)
    {
        std::erase_if(shelters, [&opens](BotShelterEllipse const& e) { return !e.Opener.IsEmpty() && !opens(e.Opener); });
    }

    /// What the members left with a creature deal to it while the puller fetches the next pack, as a share of the party's measured rate:
    /// they save their large casts for that pack.
    constexpr double RATE_LEFT_SHARE = 1.0 / 3.0;

    /// The puller fetches another pack beside the creature whose death ends the hazard only once that one dies (\a deathSec at the party's
    /// rate, below 0: not known) at the rate of those it leaves with it before the puller has walked to the pack (\a walkSec): from then
    /// on the members go to the pack's stand, and the hazard goes on while that creature lives. A boss (\a boss) is never begun beside it: its
    /// fight holds the party until its end, away from a creature that stays where it stands.
    constexpr bool FetchesBesideEnder(double deathSec, double walkSec, bool boss = false)
    {
        return !boss && deathSec >= 0.0 && deathSec <= walkSec * RATE_LEFT_SHARE;
    }

    /// The fight against the creature whose death ends the hazard is held in that creature's own shelter: the tank stands this share of its
    /// radius from the creature, in its melee reach and with the pack in the area its casts and the party's reach alike.
    constexpr float ENDER_STAND_SHARE = 0.6f;
    constexpr uint32 ENDER_STAND_BEARINGS = 12;

    /// The one of \a shelters the creature at (x, y) stands in and makes itself (an effect round it, or one its fight opens); -1: none.
    inline int32 EnderShelter(std::vector<BotShelterEllipse> const& shelters, float x, float y)
    {
        for (std::size_t i = 0; i < shelters.size(); ++i)
            if ((!shelters[i].Effect.IsEmpty() || !shelters[i].Opener.IsEmpty()) && InEllipse(shelters[i], x, y, 0.0f))
                return int32(i);
        return -1;
    }

    /// The places in \a shelter the tank can hold that fight at, the one nearest to \a from first, then on both sides of it.
    inline std::vector<Point> EnderStands(BotShelterEllipse const& shelter, Point from)
    {
        std::vector<Point> places;
        float const toward = std::atan2(from.second - shelter.Y, from.first - shelter.X);
        for (uint32 i = 0; i < ENDER_STAND_BEARINGS; ++i)
        {
            float const turn = float(2.0 * M_PI) / float(ENDER_STAND_BEARINGS) * float((i + 1) / 2) * (i % 2 ? 1.0f : -1.0f);
            places.emplace_back(shelter.X + ENDER_STAND_SHARE * shelter.RadiusX * std::cos(toward + turn),
                shelter.Y + ENDER_STAND_SHARE * shelter.RadiusY * std::sin(toward + turn));
        }
        return places;
    }

    /// Whether the shelter order alone moves its member: it seeks and has a spot (\a hasSpot) in a shelter. One that waits outside a
    /// ground hazard (\a waits) or found no shelter is moved by the run's other orders too.
    constexpr bool OrderMoves(bool seeks, bool hasSpot, bool waits) { return seeks && hasSpot && !waits; }

    /// A member in its shelter lets an area strike come this near (\a strikeSec) before it walks the \a exitYd out of it: the walk at
    /// \a speedYd a second and `STRIKE_SPARE_SEC`. Below 0: no cast that lands at a known time, which is left at once.
    constexpr float STRIKE_SPARE_SEC = 1.3f;
    constexpr bool StaysUnder(float strikeSec, float exitYd, float speedYd)
    {
        return strikeSec >= 0.0f && speedYd > 0.0f && strikeSec > std::max(exitYd, 0.0f) / speedYd + STRIKE_SPARE_SEC;
    }

    /// A cast that imprisons members where they stand lands \a landMs from now (below 0: none known) and the hazard comes in
    /// \a untilHazardMs: whether the seek starts now, so that the member with the longest walk (\a walkMs) is in shelter before it lands.
    /// A prison that lands `PRISON_HELD_MS` before the hazard is broken by then.
    constexpr uint32 PRISON_HELD_MS = 8000;
    constexpr uint32 PRISON_SPARE_MS = 1000;
    constexpr bool SeeksBeforePrison(int32 landMs, uint32 untilHazardMs, uint32 walkMs)
    {
        return landMs >= 0 && uint32(landMs) < untilHazardMs && untilHazardMs - uint32(landMs) <= PRISON_HELD_MS
            && uint32(landMs) <= walkMs + PRISON_SPARE_MS;
    }

    /// Whether a damage dealer helps to break a member's prison before it goes into shelter: the walk to it (\a walkMs), the strikes (its \a health at
    /// \a ratePerSec, the damage on all enemies of every dealer that strikes it, of which the prison gets PRISON_RATE_SHARE) and the walk from there to its
    /// shelter (\a backMs) end before the hazard. A dealer with the health for it (\a healthPct) comes in up to PRISON_FREE_LATE_MS after the hazard's start:
    /// that costs it less than a prison only its member strikes costs that one. The member it frees has about the same walk.
    constexpr double PRISON_RATE_SHARE = 0.5;
    constexpr uint32 PRISON_FREE_SPARE_MS = 1000;
    constexpr uint32 PRISON_FREE_LATE_MS = 2000;
    constexpr float PRISON_FREE_LATE_PCT = 80.0f;
    /// A dealer this near a prison strikes it with the others.
    constexpr float PRISON_STRIKER_YD = 20.0f;
    constexpr bool FreesFirst(uint32 walkMs, double health, double ratePerSec, uint32 backMs, uint32 untilHazardMs, float healthPct)
    {
        double const lateMs = healthPct >= PRISON_FREE_LATE_PCT ? double(PRISON_FREE_LATE_MS) : -double(PRISON_FREE_SPARE_MS);
        return ratePerSec > 0.0 && double(walkMs) + health / (ratePerSec * PRISON_RATE_SHARE) * 1000.0 + double(backMs) <= double(untilHazardMs) + lateMs;
    }

    /// Whether the creature whose death ends the hazard is dead before the next one starts (\a untilHazardMs).
    constexpr bool EndsBefore(double deathSec, uint32 untilHazardMs)
    {
        return deathSec >= 0.0 && deathSec * 1000.0 < double(untilHazardMs);
    }

    /// Whether the tank stays on its shelter now, and why.
    struct LeaveDecision
    {
        bool Hold = false;
        char const* Why = "in_time";
    };

    /// The tank leaves a shelter in the calm when it is in one again \a neededMs later, before the hazard (\a untilHazardMs).
    /// A way out no calm (\a calmMs) can hold starts in the first half of the calm.
    inline LeaveDecision Leave(uint32 neededMs, uint32 calmMs, uint32 untilHazardMs)
    {
        if (neededMs > calmMs)
            return { untilHazardMs < calmMs / 2, "longer_than_calm" };
        if (neededMs > untilHazardMs)
            return { true, "wind_first" };
        return {};
    }

    /// What a walk's end keeps of the calm: the \a shelterMs to the shelter next to it (0: none known there), at most \a awayMs.
    constexpr uint32 EndLeadMs(uint32 shelterMs, uint32 awayMs) { return shelterMs && shelterMs < awayMs ? shelterMs : awayMs; }

    /// A party that walks past creatures without a fight may take the last of its way into the shelter behind them, a walk of \a shelterMs, in the
    /// hazard's first seconds: what of that walk the calm has to hold. Never 0, which says that no shelter is known.
    constexpr uint32 PASSED_LATE_MS = 2000;
    constexpr uint32 PassedLeadMs(uint32 shelterMs) { return shelterMs > PASSED_LATE_MS ? shelterMs - PASSED_LATE_MS : 1; }

    /// The place on the walk along \a points that lies \a reachYd of it before its end, and the yards to there (\a yd): its start when the
    /// whole walk is shorter.
    inline Point TurnsBackAt(std::vector<Point> const& points, float reachYd, float& yd)
    {
        yd = 0.0f;
        if (points.empty())
            return {};
        auto const length = [&](std::size_t i) { return std::hypot(points[i].first - points[i - 1].first, points[i].second - points[i - 1].second); };
        for (std::size_t i = 1; i < points.size(); ++i)
            yd += length(i);
        float const wholeYd = yd;
        yd = std::max(0.0f, wholeYd - reachYd);
        float left = yd;
        for (std::size_t i = 1; i < points.size(); ++i)
        {
            float const step = length(i);
            if (step > 0.0f && left <= step)
                return { points[i - 1].first + (points[i].first - points[i - 1].first) * left / step,
                    points[i - 1].second + (points[i].second - points[i - 1].second) * left / step };
            left -= step;
        }
        return points.back();
    }

    /// The yards of the walk along \a points before it leaves the hazard's reach (past \a edge) for good, and where it leaves it
    /// (\a out). None: the walk ends in its reach.
    inline std::optional<float> ExposedYd(std::vector<Point> const& points, BotShelterEdge const& edge, Point& out)
    {
        auto const past = [&edge](Point const& at) { return edge.PastYd(at.first, at.second); };
        if (points.empty() || past(points.back()) >= 0.0f)
            return std::nullopt;
        std::size_t last = points.size();
        for (std::size_t i = 0; i < points.size(); ++i)
            if (past(points[i]) >= 0.0f)
                last = i;
        if (last == points.size())
        {
            out = points.front();
            return 0.0f;
        }
        float yd = 0.0f;
        for (std::size_t i = 1; i <= last; ++i)
            yd += std::hypot(points[i].first - points[i - 1].first, points[i].second - points[i - 1].second);
        Point const& a = points[last];
        Point const& b = points[last + 1];
        float const part = past(a) / (past(a) - past(b));
        out = { a.first + (b.first - a.first) * part, a.second + (b.second - a.second) * part };
        return yd + std::hypot(out.first - a.first, out.second - a.second);
    }

    /// What the seek changes in the gather of a puller that has creatures on it. The members wait in the shelter: a puller that draws on, or
    /// closes its pack elsewhere, stands in the hazard alone, out of the healer's sight. While it walks (\a stands false) it leaves the
    /// creatures not drawn yet and brings the others to its shelter spot, unless its stand is there already (\a standYd from the stand to the
    /// spot); at a stand off the spot (\a spotYd from it) the gather ends, and the fight moves into the shelter. A spot it cannot reach
    /// in time (\a inTime, `GatherInTime`) changes nothing: the way there takes the pack through the hazard and past creatures not drawn yet.
    enum class GatherSeek : uint8 { GoesOn, ToShelter, Ends };
    constexpr float GATHER_SPOT_YD = 3.0f;
    /// Whether a member casting a raise ends the cast (\a castLeftMs) before it walks to its shelter (\a walkMs): the walk still ends before
    /// the hazard (\a untilHazardMs, 0 while it runs).
    constexpr bool RaisesFirst(uint32 castLeftMs, uint32 walkMs, uint32 untilHazardMs) { return castLeftMs + walkMs <= untilHazardMs; }
    /// Whether a way of \a walkMs to the spot ends before the hazard (\a untilHazardMs, 0 while it runs), or a short part of it later: logged
    /// parties run into their first shelter through the hazard's first seconds.
    constexpr uint32 GATHER_LATE_MS = 4500;
    constexpr bool GatherInTime(uint32 walkMs, uint32 untilHazardMs) { return walkMs <= untilHazardMs + GATHER_LATE_MS; }
    constexpr GatherSeek SeekInGather(bool stands, float spotYd, float standYd, bool inTime)
    {
        if (!inTime)
            return GatherSeek::GoesOn;
        if (stands)
            return spotYd > GATHER_SPOT_YD ? GatherSeek::Ends : GatherSeek::GoesOn;
        return standYd > GATHER_SPOT_YD ? GatherSeek::ToShelter : GatherSeek::GoesOn;
    }

    /// Whether the tank on its way out of the hazard's reach goes on when the others seek shelter: \a outMs of the way are left and end
    /// \a WALK_OUT_SPARE_MS before the hazard (\a untilHazardMs).
    constexpr uint32 WALK_OUT_SPARE_MS = 1000;
    constexpr bool WalksOut(uint32 outMs, uint32 untilHazardMs) { return outMs + WALK_OUT_SPARE_MS <= untilHazardMs; }

    /// Whether a way that starts outside the hazard's reach goes into it (\a turnInReach: where the tank turns back lies in it) too late to be
    /// in a shelter \a neededMs later, before the hazard (\a untilHazardMs, 0 while it runs). Outside its reach the party waits the hazard
    /// out unharmed; inside, with no shelter near the edge, it stands in all of it.
    inline bool EntersTooLate(bool turnInReach, uint32 neededMs, uint32 calmMs, uint32 untilHazardMs)
    {
        return turnInReach && Leave(neededMs, calmMs, untilHazardMs).Hold;
    }

    /// Whether a gather is fought where its puller stands, outside the hazard's reach: creatures fight it (\a fights), the pack it walks to
    /// is not drawn yet (\a legLeft), and the way there enters the reach too late (\a tooLate).
    constexpr bool StandsBeforeReach(bool inReach, bool fights, bool legLeft, bool tooLate) { return !inReach && fights && legLeft && tooLate; }

    /// A hazard that meets a gather's draw interrupts it: the puller waits it out with the creatures it drew, the members strike them there, and
    /// the draw goes on with the legs left once the hazard has passed.
    enum class DrawPause : uint8
    {
        None,       // the draw goes on
        Here,       // outside the hazard's reach the puller stands where it is
        Shelter,    // it goes to its shelter
        Edge        // it goes back the way it came, out of the hazard's reach
    };
    constexpr uint32 NO_WAY_MS = 0xFFFFFFFF;
    /// The longest a gather's draw waits in all: the seek and the hazard, twice.
    constexpr uint32 DRAW_PAUSE_MAX_MS = 35000;
    struct DrawView
    {
        bool InReach = false;               // the puller stands in the hazard's reach
        bool Seeks = false;                 // the party seeks shelter: the hazard is on or near
        bool Fights = false;                // drawn creatures fight it
        bool LegsLeft = false;              // creatures of the gather are not drawn yet
        bool TooLate = false;               // outside the reach: the next leg enters it too late (`EntersTooLate`)
        bool Waits = false;                 // the draw waits already
        bool LegOutside = false;            // the next leg's creature is drawn from outside the reach
        uint32 HeldMs = 0;                  // the gather's waits so far
        uint32 UntilHazardMs = 0;           // 0 while it is on
        uint32 UntilCalmMs = 0;             // until the coming or current hazard ends
        uint32 ShelterMs = NO_WAY_MS;       // the walk to the puller's shelter
        uint32 EdgeMs = NO_WAY_MS;          // the walk back out of the reach
        bool Through = false;               // the draw ends in the shelter at its stand in time (`DrawsThrough`)
    };
    /// Outside the reach a wait lasts as long as the seek. Inside, a shelter reached in time comes first: it lies on the way on. Else the puller takes the nearer way out of the hazard, unless the hazard ends
    /// before it is there.
    constexpr DrawPause PausesDraw(DrawView const& view)
    {
        if (!view.LegsLeft || view.HeldMs >= DRAW_PAUSE_MAX_MS || (view.Through && view.Fights))
            return DrawPause::None;
        // Before the first creature is drawn the puller goes into the shelter with its party: drawing on it stands in another one alone.
        if (!view.Fights)
            return view.InReach && view.Seeks && !view.LegOutside && view.ShelterMs != NO_WAY_MS && GatherInTime(view.ShelterMs, view.UntilHazardMs)
                ? DrawPause::Shelter : DrawPause::None;
        if (!view.InReach)
            return view.TooLate || (view.Waits && view.Seeks && !view.LegOutside) ? DrawPause::Here : DrawPause::None;
        if (!view.Seeks || view.LegOutside)
            return DrawPause::None;
        if (view.ShelterMs != NO_WAY_MS && GatherInTime(view.ShelterMs, view.UntilHazardMs))
            return DrawPause::Shelter;
        bool const edge = view.EdgeMs <= view.ShelterMs;
        if ((edge ? view.EdgeMs : view.ShelterMs) >= view.UntilCalmMs)
            return DrawPause::None;
        return edge ? DrawPause::Edge : DrawPause::Shelter;
    }

    /// The same for the walk to the stand once nothing is left to draw: a shelter it reaches becomes the stand (`SeekInGather`), so only a wait
    /// outside the reach is taken.
    constexpr DrawPause PausesWalk(DrawPause pause) { return pause == DrawPause::Shelter ? DrawPause::None : pause; }

    /// Whether a member in the hazard's reach goes out of it to the puller, which waits there with the creatures it drew (\a pullerOutside),
    /// instead of into its shelter: it does not reach that in time (\a shelterMs), and the way out (\a outMs) is shorter.
    constexpr bool WaitsWithPuller(bool pullerOutside, uint32 shelterMs, uint32 outMs, uint32 untilHazardMs)
    {
        return pullerOutside && !GatherInTime(shelterMs, untilHazardMs) && outMs < shelterMs;
    }

    /// While the way to a pack would meet the hazard (`Leave`: wind_first), the tank walks on to a shelter nearer to the pack: it is
    /// there \a slackMs before the hazard and \a gainYd of the way is behind it.
    constexpr float WALK_ON_MIN_YD = 20.0f;
    constexpr bool WalksOn(uint32 walkMs, uint32 slackMs, uint32 untilHazardMs, float gainYd)
    {
        return gainYd >= WALK_ON_MIN_YD && walkMs + slackMs <= untilHazardMs;
    }

    /// What a member at the edge of the hazard's area waits for while nobody is in it. The hazard's cycle starts with the first
    /// one that enters, seconds before the hazard and farther from the first shelter than that: a member that enters alone stands
    /// in all of it without a healer.
    enum class OpenWait : uint8 { None, Tank, Party };
    inline char const* OpenWaitName(OpenWait wait)
    {
        switch (wait)
        {
            case OpenWait::None:  return "opens";
            case OpenWait::Tank:  return "tank_opens";
            case OpenWait::Party: return "party_apart";
        }
        return "?";
    }

    /// The tank enters first, once every living member stands by it and nobody is dead (\a gathered); the others follow in the
    /// calm. Without a living tank whoever is there enters once they are together. Nobody waits longer than \a boundMs.
    constexpr OpenWait OpensArea(bool isTank, bool tankAlive, bool gathered, uint32 waitedMs, uint32 boundMs)
    {
        if (waitedMs >= boundMs)
            return OpenWait::None;
        if (!isTank && tankAlive)
            return OpenWait::Tank;
        return gathered ? OpenWait::None : OpenWait::Party;
    }

    /// How long a member waits at the edge for the others at most. A wiped party's members come back apart, the last release and the run
    /// from the entrance included: one that enters before them starts the cycle and stands in the hazard with no shelter in reach.
    constexpr uint32 OpenBoundMs(bool recovering) { return recovering ? 200000 : 60000; }

    /// How long before the hazard the seek starts for the walks (\a walksMs) of the members out of shelter: the longest one and
    /// \a slackMs, at least \a minMs and at most the calm.
    inline uint32 LeadMs(std::vector<uint32> const& walksMs, uint32 slackMs, uint32 minMs, uint32 calmMs)
    {
        uint32 lead = minMs;
        for (uint32 const walk : walksMs)
            lead = std::max(lead, walk + slackMs);
        return std::max(minMs, std::min(lead, calmMs));
    }

    /// The area effect a shelter consists of (`BotShelterEllipse::Effect`): a hazard to every member but one sheltering there.
    struct ShelterEffect
    {
        int32 Index = -1;           // the shelter ellipse
        BotHazard::EscapeShape Shape;
    };

    /// Where a member would draw creatures that are not in the fight: the reach of those the run leaves standing, and of
    /// those it fights later.
    /// Whether a member keeps out of the reach (\a reachYd) of a creature of the party's own pull that is not in the fight: the tank is not
    /// there, nor goes there. \a tankYd: the tank, or the shelter it walks to, from the creature.
    constexpr float WITH_TANK_YD = 5.0f;
    constexpr bool LeavesToTank(bool isTank, float tankYd, float reachYd) { return !isTank && tankYd > reachYd + WITH_TANK_YD; }

    struct IdleReach
    {
        std::vector<BotHazard::EscapeShape> Left;
        std::vector<BotHazard::EscapeShape> Later;

        bool Empty() const { return Left.empty() && Later.empty(); }
    };

    /// What sheltering at \a at and the walk there (\a points) draw: 0 nothing, 1 a creature the run fights later, 2 one it
    /// leaves standing. The nearest shelter of the lowest value is the one to walk to, and one of 2 is none.
    TC_GAME_API uint32 Draws(IdleReach const& idle, Point at, std::vector<Point> const& points);

    /// One member's view: where it stands, the hazard shapes round it, the shelters and how it walks.
    struct View
    {
        Point Bot;
        std::vector<BotHazard::EscapeShape> Shapes;
        std::vector<ShelterEffect> Effects;
        IdleReach Idle;
        std::vector<BotShelterEllipse> Shelters;
        BotShelterPlan::Walk Path;
        float ReachYd = 0.0f;       // the walk the member ends before the instance hazard does: another shelter lies within it
        float HazardInSec = 0.0f;   // the instance hazard begins in this time (0: it runs)
        float SpeedYd = 7.0f;       // the member's run, yards a second
        float HealthPct = 100.0f;   // how much longer in the hazard it bears for the party's shelter (`JoinLateMs`)
    };

    /// Where a member goes: its spot, and the waypoint it walks to first when the straight way there enters a hazard.
    struct Goal
    {
        int32 Index = -1;           // the shelter ellipse (-1: none is hazard-free and reached; the member waits)
        Point Spot;
        float PathYd = 0.0f;
        bool HasLeg = false;
        Point Leg;
        int32 Side = 0;             // the side round the hazard the waypoint lies on (+1 counter-clockwise, -1 clockwise)
    };

    /// The hazard shapes for a member sheltering in \a index (-1: in none): every one but the effect that shelter consists of.
    TC_GAME_API std::vector<BotHazard::EscapeShape> ShapesFor(View const& view, int32 index);
    /// Whether \a at lies out of every one of \a shapes by \a clearanceYd.
    TC_GAME_API bool Clear(std::vector<BotHazard::EscapeShape> const& shapes, Point at, float clearanceYd);
    /// Whether the walk along \a points enters none of \a shapes (each grown by `WALK_CLEARANCE_YD`). A shape that holds the
    /// walk's start is left without going deeper into it and not entered again.
    TC_GAME_API bool WalkClear(std::vector<BotHazard::EscapeShape> const& shapes, std::vector<Point> const& points);
    /// Where member \a slot stands in shelter \a e round the tank's spot \a centre: on the ring as far out as the shelter goes
    /// that way.
    TC_GAME_API Point MemberSpot(BotShelterEllipse const& e, Point centre, uint32 slot);
    /// Where a melee member with its place at \a spot strikes a target at \a target from inside shelter \a e: \a spot when it
    /// reaches from there, else the first point toward the target, from the spot or from the shelter's centre, that lies inside
    /// the rim, out of every one of \a shapes and within \a reachYd (centre to centre), else the nearest other place inside (`SpotsIn`) that
    /// is all of that. None: no such point, the target stands too far outside.
    TC_GAME_API std::optional<Point> StrikeSpot(BotShelterEllipse const& e, std::vector<BotHazard::EscapeShape> const& shapes, Point spot,
        Point target, float reachYd);
    /// The hazard-free spots of shelter \a e, nearest \a prefer first (\a prefer itself when it is one).
    TC_GAME_API std::vector<Point> SpotsIn(BotShelterEllipse const& e, std::vector<BotHazard::EscapeShape> const& shapes, Point prefer);
    /// Two shelters whose centres lie further apart than this put a healer on one out of reach of a member on the other: a 40 yd heal
    /// less the way both stand off the centre.
    constexpr float HEAL_APART_YD = 30.0f;
    /// Whether a member leaves the shelter it stands on for the tank's, \a apartYd between their centres (below 0: it stands on none):
    /// the healer and the members it keeps up are out of each other's reach for as long as the hazard runs when the two lie far apart.
    TC_GAME_API bool LeavesForTanks(float apartYd);
    /// Whether shelter \a index is the one the tank and the healer end in together (\a sharedIndex; -1: none is): chosen for both, or the healer's that the
    /// tank goes to. A damage dealer goes there past the
    /// same creatures: alone in another one it is out of the healer's reach until the hazard is over.
    constexpr bool PartysShelter(int32 index, int32 sharedIndex) { return index >= 0 && index == sharedIndex; }
    /// Whether the members stay with a tank that has no shelter: it fights, or the party has creatures behind it that it passed. A member that goes for a
    /// shelter of its own then meets, alone, what the party passed or what lies ahead.
    constexpr bool HoldsParty(bool tankFights, bool passedCreatures) { return tankFights || passedCreatures; }
    /// Whether a member waits the hazard out beside its \a fighting tank (`HoldsParty`) instead of in a shelter \a goalYd from the tank, out of heal reach of it: it is in
    /// that reach now (\a hereYd). The fight goes on without the shelter's healer, and the hazard costs less than that.
    constexpr bool StaysBesideTank(bool fighting, float hereYd, float goalYd) { return fighting && hereYd <= HEAL_APART_YD && goalYd > HEAL_APART_YD; }
    /// Whether a member out of heal reach of its \a fighting tank (\a hereYd) goes back to the tank instead of into a shelter that lies out of that reach too
    /// (\a goalYd from the tank; below 0: it has none). The walk of \a walkMs may end a little after the hazard began (\a lateMs): logged members that
    /// fell behind run to their tank through its first seconds.
    constexpr bool ReturnsToTank(bool fighting, float hereYd, float goalYd, uint32 walkMs, uint32 untilHazardMs, uint32 lateMs)
    {
        return fighting && hereYd > HEAL_APART_YD && (goalYd < 0.0f || goalYd > HEAL_APART_YD) && walkMs <= untilHazardMs + lateMs;
    }
    /// Whether a shelter \a tankYd from the tank and from the shelter it goes to is no order for a member: the \a healer goes to none out of the party's heal reach, and
    /// another member to none out of the tank's and the healer's (\a healerYd; below 0: there is no healer) that it reaches only after the hazard began (\a late). The hazard
    /// is on it all the way there, and nobody heals it.
    constexpr bool Strays(bool healer, float tankYd, float healerYd, bool late)
    {
        return tankYd > HEAL_APART_YD && (healer || (late && (healerYd < 0.0f || healerYd > HEAL_APART_YD)));
    }
    /// The way back ends this near to the tank; the member waits this far from it.
    constexpr float BACK_YD = 15.0f;
    constexpr float BACK_STAND_YD = 5.0f;
    /// Whether the tank's own fight moves it, not its shelter order: a victim that does not fight yet (\a victimFights) does not lead a puller out of the
    /// shelter it waits in before it draws on (\a waits).
    constexpr bool TankFights(bool victimFights, bool waits) { return victimFights || !waits; }
    /// How long after the hazard began a member may come to the tank's shelter instead of one of its own out of heal reach: a member with this
    /// much health bears a few seconds of the hazard, and alone nobody heals or dispels it until the hazard is over.
    constexpr float JOIN_LATE_HEALTH_PCT = 80.0f;
    constexpr uint32 JoinLateMs(float healthPct) { return healthPct >= JOIN_LATE_HEALTH_PCT ? GATHER_LATE_MS : 1000; }
    /// Whether a member goes to the party's shelter, \a walkMs away, instead of its own, \a ownMs away and out of heal reach of it: what counts is the time in the
    /// hazard the longer walk adds to that of the walk to its own (`JoinLateMs`). A walk that adds some ends no later than `JOIN_EXPOSED_MS` after the
    /// hazard began. A member with no shelter of its own stands in the hazard to its end: that is its \a ownMs.
    constexpr uint32 JOIN_EXPOSED_MS = 8000;
    constexpr bool JoinsParty(uint32 walkMs, uint32 ownMs, uint32 untilHazardMs, float healthPct)
    {
        return walkMs <= untilHazardMs + JoinLateMs(healthPct) || walkMs <= ownMs
            || (walkMs <= ownMs + JoinLateMs(healthPct) && walkMs <= untilHazardMs + JOIN_EXPOSED_MS);
    }
    /// Whether a member that crossed the edge of the hazard's reach ahead of its tank steps back over it, \a backMs away, and goes in with the party after the hazard: the
    /// tank still stands outside, nobody fights, and the walk to a shelter, \a shelterMs, ends too late for the hazard.
    constexpr bool StepsBack(bool tankOutside, bool fights, uint32 backMs, uint32 shelterMs, uint32 untilHazardMs)
    {
        return tankOutside && !fights && shelterMs > untilHazardMs && backMs < shelterMs;
    }
    /// Whether a member's order to a shelter stands although a hazard covers its way: a prison or a root holds it (\a held) outside every shelter (\a inside), so another
    /// one is no nearer, and the hazard may be over once it walks.
    constexpr bool WaitsForRelease(bool held, bool inside) { return held && !inside; }

    /// Whether a damage dealer first helps to break the prison of a member that the jailer's strike reaches where it is held (it lands in \a strikeMs;
    /// below 0: none is coming): that strike costs more than the hazard's first seconds. It strikes the prison for PRISON_STRIKE_MS or more when it walks
    /// there (\a walkMs, 0: it stands at it), leaves with the time its own way out of the strike takes (\a outMs), and is in its shelter (\a backMs from the
    /// prison) not later than its health bears. The strikes of every dealer that goes there break the prison after \a breakMs: nobody stays longer.
    constexpr bool FreesFromStrike(uint32 walkMs, int32 strikeMs, uint32 outMs, uint32 backMs, uint32 untilHazardMs, float healthPct, uint32 breakMs)
    {
        int64 const leavesMs = int64(strikeMs) - int64(outMs) - BotHazard::PRISON_STAY_SPARE_MS;
        return strikeMs >= 0 && leavesMs > (walkMs ? int64(walkMs) + BotHazard::PRISON_STRIKE_MS : 0)
            && std::min(leavesMs, int64(walkMs) + int64(breakMs)) + int64(std::max(outMs, backMs)) <= int64(untilHazardMs) + JoinLateMs(healthPct);
    }

    /// Whether a gather's draw goes on through a coming hazard: its stand lies in a shelter (\a standShelters), one the gather's own creatures
    /// open included, and the puller is there over the legs left (\a walkMs) before the hazard or little later. Logged tanks draw on to that shelter
    /// through the hazard's first seconds; a wait on the way costs the warning and the whole hazard with half the pack drawn.
    constexpr bool DrawsThrough(bool standShelters, uint32 walkMs, uint32 untilHazardMs, float healthPct)
    {
        return standShelters && walkMs <= untilHazardMs + JoinLateMs(healthPct);
    }

    /// The yards of a draw from \a from over the creatures left (\a legs) to its stand, whose way without them is \a wayYd long: each creature adds
    /// its detour from the straight line.
    inline float DrawYd(Point const& from, std::vector<Point> const& legs, Point const& stand, float wayYd)
    {
        auto const yd = [](Point const& a, Point const& b) { return std::hypot(a.first - b.first, a.second - b.second); };
        Point at = from;
        float sum = 0.0f;
        for (Point const& leg : legs)
        {
            sum += yd(at, leg);
            at = leg;
        }
        return wayYd + std::max(0.0f, sum + yd(at, stand) - yd(from, stand));
    }

    /// A shelter behind creatures the party has passed without a fight counts as watched by one of them this far round its centre: the way back
    /// to it wakes them.
    constexpr float PASSED_SHELTER_YD = 3.0f;

    /// One shelter as the tank and the healer see it: the walks of both to it and what sheltering there draws (`Draws`), the larger of the two.
    struct SharedOption
    {
        int32 Index = -1;
        uint32 TankMs = 0;
        uint32 HealerMs = 0;
        uint32 Draws = 0;
        uint32 Apart = 0;       // the party's other members that do not get there in time or draw creatures on the way, while nothing fights the tank
        uint32 ClearMs = 0;     // until the last strike over it is over and a member back in it: neither stands in it sooner (`ClearsInMs`)
    };
    /// When shelter \a index has a hazard-free spot for \a view's member: 0 at once; else when the running casts and the areas members carry that cover it are over,
    /// with the walk back from their edge. None: ground that stays covers it.
    TC_GAME_API std::optional<uint32> ClearsInMs(View const& view, int32 index);
    /// Whether a member of the pair takes a shelter \a walkMs away: a few seconds of the hazard cost less than all of it out of heal reach.
    constexpr bool InSharedTime(uint32 walkMs, uint32 untilHazardMs) { return GatherInTime(walkMs, untilHazardMs); }
    /// The one shelter of \a options for the tank and the healer: \a keep (the one the tank stands in, or was sent to before) while it serves
    /// both, else the one that leaves the fewest members in another (`Apart`), that draws least, that the later of the two reaches least late, and nearest to the tank. -1: none serves both.
    TC_GAME_API int32 SharedShelter(std::vector<SharedOption> const& options, int32 keep, uint32 untilHazardMs);

    /// The shelter `SharedShelter` keeps: the one the pair was sent to before (\a shared) or the tank stands in (\a inside); at the start of a seek
    /// the one at the stand the tank brings its drawn pack to (\a stand). A shelter nearer to the healer turns the tank back from its
    /// stand and the creatures there, with the pack behind it. -1: none.
    constexpr int32 KeptShelter(int32 inside, int32 shared, int32 stand)
    {
        return shared < 0 && stand >= 0 ? stand : inside >= 0 ? inside : shared;
    }
    /// A shelter whose rim lies this near to a stand is the stand's.
    constexpr float STAND_SHELTER_YD = 5.0f;

    /// Whether a tank with no shelter that serves the healer too goes to the healer's own: nothing fights it (\a fights), so no pack holds it where it
    /// stands, and the shelter nearest to it lies out of heal reach of the healer's (\a apartYd between the two; below 0: it has none), past creatures
    /// that would be fought there without a heal. Its walk of \a walkMs is the one a shared shelter allows; one with no shelter goes later too, as long as
    /// the walk leaves it no longer than `FOLLOW_EXPOSED_MS` in the hazard: where it stands it bears all of it, out of the healer's reach.
    constexpr uint32 FOLLOW_EXPOSED_MS = 8000;
    constexpr bool TankJoinsHealer(bool fights, float apartYd, uint32 walkMs, uint32 untilHazardMs)
    {
        return !fights && (apartYd < 0.0f ? walkMs <= untilHazardMs + FOLLOW_EXPOSED_MS : apartYd > HEAL_APART_YD && InSharedTime(walkMs, untilHazardMs));
    }

    /// Whose walks set how long before the hazard the seek starts: the tank's, and every member's while the party looks for each other (\a recovering) or its
    /// tank fights nothing (\a tankFights) and finds no shelter (\a tankFinds) that wakes no creature. It goes to the healer's then, and the walk there is the party's.
    constexpr bool MeasuresAll(bool recovering, bool tankFights, bool tankFinds) { return recovering || (!tankFights && !tankFinds); }

    /// Whether the healer outside the hazard's reach follows the tank in although the hazard is near or on: where the tank shelters
    /// (\a apartYd from the healer's place) lies out of its reach, and its walk of \a walkMs leaves it no longer than `FOLLOW_EXPOSED_MS` in the hazard.
    constexpr float FOLLOW_HEALTH_PCT = 80.0f;
    constexpr bool FollowsIn(float apartYd, uint32 walkMs, uint32 untilHazardMs, float healthPct)
    {
        return apartYd > HEAL_APART_YD && walkMs <= untilHazardMs + FOLLOW_EXPOSED_MS && healthPct >= FOLLOW_HEALTH_PCT;
    }
    /// The member's goal: a hazard-free spot of shelter \a first nearest \a prefer, else of another ellipse of the same
    /// shelter, else of the nearest other shelter within `ReachYd`; `Index` -1 when none is hazard-free and reached.
    TC_GAME_API Goal Choose(View const& view, int32 first, Point prefer);
    /// Where the member waits for a hazard on its way to shelter \a index to pass: the last place of the walk there that lies out of every hazard and out of the
    /// reach of the idle creatures. None: it stands in one already, no walk leads there, or the first step enters one.
    TC_GAME_API std::optional<Point> WaitPlace(View const& view, int32 index);
    /// Whether the goal is chosen again with what the walks there wake: the walk to shelter \a first was weighed for both and needs no second look
    /// (\a weighed: false), and a strike over it sends the member to another one, \a chosen.
    constexpr bool WeighsAgain(int32 first, int32 chosen, bool weighed) { return !weighed && chosen >= 0 && chosen != first; }
    /// Whether the member keeps \a goal: its spot is still hazard-free and a hazard-free walk leads there. Updates the
    /// waypoint of the walk.
    TC_GAME_API bool Keep(View const& view, Goal& goal);
}

#endif // TRINITYCORE_BOT_SHELTER_PLAN_H
