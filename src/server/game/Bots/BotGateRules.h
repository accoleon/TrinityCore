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

#ifndef TRINITYCORE_BOT_GATE_RULES_H
#define TRINITYCORE_BOT_GATE_RULES_H

#include "BotGatePart.h"
#include "BotDungeonRoute.h"
#include "BotPatrolRules.h"
#include "BotHypot.h"
#include "Define.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <utility>
#include <vector>

/// The decisions of the dungeon gate lane (`BotGateOrders`) on plain values, so they are tested offline.
namespace BotGateRules
{
    /// Where a gate stands: given up, its world state reached, or short of it (the gate holds its boss's step).
    enum class Stand : uint8 { GivenUp, Reached, Short };
    constexpr Stand StandOf(bool gaveUp, int32 have, int32 needed)
    {
        return gaveUp ? Stand::GivenUp : have >= needed ? Stand::Reached : Stand::Short;
    }

    /// The gate's clocks run while the gate leads the walk. After \a gapMs without an evaluation (a fight, the route's pull)
    /// they move on by the gap from \a shiftMs on; from \a repickMs on a \a chosen spawn is dropped too, unless the last use
    /// still settles.
    struct GapStep
    {
        bool Shift = false;
        bool Repick = false;
    };
    constexpr GapStep GapStepOf(uint32 gapMs, uint32 shiftMs, uint32 repickMs, bool chosen, bool settled)
    {
        bool const shift = gapMs >= shiftMs;
        return { shift, shift && gapMs >= repickMs && chosen && settled };
    }

    /// The stall clock of the walk to the chosen spawn: it restarts on another spawn and on each yard gained, and the spawn is
    /// given up once it ran \a boundMs.
    enum class Stall : uint8 { Restart, Waits, GiveUp };
    constexpr Stall StallOf(bool sameSpawn, bool clockRuns, float yd, float bestYd, uint32 clockMs, uint32 boundMs)
    {
        if (!sameSpawn || !clockRuns || yd < bestYd - 1.0f)
            return Stall::Restart;
        return clockMs >= boundMs ? Stall::GiveUp : Stall::Waits;
    }

    /// A member that may use the spawn. \a Walking: it was just sent walking to a held use.
    struct Candidate
    {
        float Yd = 0.0f;
        bool Puller = false;
        bool Walking = false;
    };

    /// The index of the member that uses the spawn, `candidates.size()` for none: the nearest, the first among equals. A
    /// \a held use roots its user for a channel: a member already walking to it is not asked again, and the puller takes it
    /// only when no other member can and none is on its way.
    inline std::size_t PickUser(std::vector<Candidate> const& candidates, bool held)
    {
        std::size_t const none = candidates.size();
        std::size_t user = none;
        std::size_t puller = none;
        bool otherWalking = false;
        for (std::size_t i = 0; i < candidates.size(); ++i)
        {
            Candidate const& candidate = candidates[i];
            if (held && candidate.Walking)
            {
                otherWalking = otherWalking || !candidate.Puller;
                continue;
            }
            if (held && candidate.Puller)
            {
                puller = i;
                continue;
            }
            if (user == none || candidate.Yd < candidates[user].Yd)
                user = i;
        }
        return user == none && !otherWalking ? puller : user;
    }

    /// How long a spawn given up for the \a times-th time is set aside before it is open again: \a stepMs longer each time, at most
    /// \a maxMs.
    constexpr uint32 AsideMs(uint32 times, uint32 stepMs, uint32 maxMs)
    {
        return times >= maxMs / stepMs ? maxMs : times * stepMs;
    }

    /// What a gate does that finds no spawn to use, or runs out of time: it waits until \a boundMs, then tries its spawns again
    /// while \a unused ones are left that it still needs, and fails without any.
    enum class Out : uint8 { Waits, Again, Fails };
    constexpr Out OutOf(uint32 waitedMs, uint32 boundMs, uint32 unused)
    {
        return waitedMs <= boundMs ? Out::Waits : unused ? Out::Again : Out::Fails;
    }

    /// A spawn is given up after a refusal that will not change (\a fatal), or \a maxFails refusals.
    constexpr bool GivesUpSpawn(bool fatal, uint32 fails, uint32 maxFails)
    {
        return fatal || fails >= maxFails;
    }

    /// What became of an executed use: open while its member channels or, without an effect yet, until \a settleMs passed;
    /// then landed when it had an \a effect (the world state rose or the spawn is spent), else missed. One whose cast was seen
    /// (\a begun) and is over without an effect was broken off: it is missed at once.
    enum class UseEnd : uint8 { Open, Landed, Missed };
    constexpr UseEnd UseEndOf(bool effect, bool channelling, uint32 sinceMs, uint32 settleMs, bool begun = false)
    {
        if (channelling)
            return UseEnd::Open;
        if (effect)
            return UseEnd::Landed;
        return !begun && sinceMs < settleMs ? UseEnd::Open : UseEnd::Missed;
    }

    // ---- the uses shared out among the members ----

    /// Whether an open use keeps the puller and the errands from its spawn: a member's errand, and a cast under way. The use the puller asked
    /// for and that has not begun is its own choice, no reason against it.
    constexpr bool TakesSpawn(bool errand, bool fired)
    {
        return errand || fired;
    }

    /// Whether a refusal that is not counted against its spawn (a fight, the member's own spell) gets its row: the first of a spawn, then one
    /// each \a everyMs.
    constexpr bool RefusalRow(bool sameSpawn, uint32 sinceMs, uint32 everyMs)
    {
        return !sameSpawn || sinceMs >= everyMs;
    }

    /// How many more spawns of a part are to be used: \a counted is the part's world state, \a needed its full value,
    /// \a spent the part's spawns already used and \a open the uses under way. A spending use needs something gathered.
    constexpr uint32 SpawnsWanted(Part part, int32 counted, int32 needed, uint32 spent, uint32 open)
    {
        if (part == Part::Any)
            return 1;
        int32 const left = part == Part::Gathers ? needed - counted - int32(open)
            : (counted < needed ? counted : needed) - int32(spent) - int32(open);
        return left > 0 ? uint32(left) : 0;
    }

    /// A member, for whether it may hold a use of its own.
    struct MemberState
    {
        bool RealPlayer = false;
        bool Alive = true;
        bool Fighting = false;          // it fights more than what is left of the pack before
        bool Controlled = false;        // stunned, feared, confused, ...
        bool Busy = false;              // a link hop, a boon's use, a gather's tag
        bool Beset = false;             // out of every healer's reach a creature strikes it or casts at it
    };
    enum class Loss : uint8 { None, NotOrdered, Dead, Fighting, Controlled, Beset, Busy };
    /// Why \a member may not hold a use, `None` when it may. It is asked before the order and on each tick of it.
    constexpr Loss LossOf(MemberState const& member)
    {
        return member.RealPlayer ? Loss::NotOrdered : !member.Alive ? Loss::Dead : member.Controlled ? Loss::Controlled
            : member.Fighting ? Loss::Fighting : member.Beset ? Loss::Beset : member.Busy ? Loss::Busy : Loss::None;
    }

    /// A member without a use. \a Rank: 0 a damage dealer, 1 the one the guide's boon needs, 2 the healer.
    struct Helper
    {
        float X = 0.0f;
        float Y = 0.0f;
        uint8 Rank = 0;
    };
    /// An unspent spawn nobody goes to. \a Clear, by helper: the way there wakes nothing.
    struct Site
    {
        float X = 0.0f;
        float Y = 0.0f;
        Part Of = Part::Gathers;
        std::vector<bool> Clear;
        float MaxDetourYd = 0.0f;       // no longer detour to this spawn (0: `ShareOut`'s own bound)
        bool Apart = false;             // X, Y are a place apart from the spawn, off the creatures beside it (`StandsApart`)
        bool Peace = false;             // its click is refused in combat
        float UseYd = 0.0f;             // the use's own length, in the yards a member walks meanwhile
    };
    /// How long a click's use is reckoned to take: its cast, and half of a channel, which ends at any moment of its length.
    constexpr uint32 ReckonedUseMs(uint32 castMs, uint32 channelMs) { return castMs + channelMs / 2; }

    /// Whether a member may be sent to a use: one whose click the core refuses in combat (\a needsPeace) is for a member out of combat, or one whose
    /// fight ends before it is there (\a fightLasts: a pack is drawn or carried on).
    constexpr bool PeaceFor(bool needsPeace, bool inCombat, bool fightLasts) { return !needsPeace || !inCombat || !fightLasts; }

    /// Whether a member's fight lasts beyond its walk to a use: a pack is drawn, held or woken (\a packComes) and the member fights more than the last
    /// creatures of the pack before (\a fightsMore, `BotPrepOrders::FightsForErrand`), which die meanwhile. So does a fight no pack comes to, a creature
    /// woken on the way, whose end is more than \a spareSec past the walk of \a walkSec: \a leftSec at the party's damage now (below 0: not known).
    constexpr bool FightLasts(bool packComes, bool fightsMore, float leftSec, float walkSec, float spareSec)
    {
        return fightsMore && (packComes || leftSec < 0.0f || leftSec > walkSec + spareSec);
    }
    /// Whether the puller itself uses a spawn: one whose click is refused in combat only where no damage dealer lives (\a dealers), or none came for it
    /// in PULLER_WAITS_MS. It draws the next pack while a member stands there.
    inline constexpr uint32 PULLER_WAITS_MS = 20000;
    constexpr bool PullerUses(bool needsPeace, uint32 dealers, uint32 waitedMs) { return !needsPeace || !dealers || waitedMs >= PULLER_WAITS_MS; }

    /// How near its spawn a member clicks on its walk: inside the click's own range (\a rangeYd, 0: none), \a arriveYd at most.
    constexpr float ClickWithin(float rangeYd, float arriveYd, float spareYd)
    {
        return rangeYd > spareYd && rangeYd - spareYd < arriveYd ? rangeYd - spareYd : arriveYd;
    }

    /// How far off its spawn a member clicks that stands beside lasting ground under it: as far as a player may click and the click's own range
    /// (\a rangeYd, 0: none) reach. Both count from body to body (\a bodiesYd; 0 where the core measures from place to place).
    constexpr float CoveredReach(float interactYd, float rangeYd, float bodiesYd)
    {
        return (rangeYd > 0.0f && rangeYd < interactYd ? rangeYd : interactYd) + bodiesYd;
    }

    /// A pack fought this near a spending spawn lays its ground under the members that stand about it, and under the one that clicks there: the
    /// members' spread, the ground's own width and the click's reach.
    inline constexpr float SPENDS_CLEAR_YD = 20.0f;
    /// The yards of walk one place for the carried pack is before the next, and the farthest from the boss.
    inline constexpr float STAND_STEP_YD = 5.0f;
    inline constexpr float STAND_FAR_YD = 75.0f;

    /// Whether the healer spends what is gathered while the puller fights: the pack carried into the gate's boss stands (\a carries, not \a drawing)
    /// and the member worst off has \a worstPct of its health. A healer on its way already (\a was) turns back later than one is sent.
    inline constexpr float HEALER_SPENDS_PCT = 75.0f;
    inline constexpr float HEALER_STAYS_PCT = 50.0f;
    constexpr bool HealerSpends(bool carries, bool drawing, float worstPct, bool was)
    {
        return carries && !drawing && worstPct >= (was ? HEALER_STAYS_PCT : HEALER_SPENDS_PCT);
    }

    /// How many members more than wanted are sent to gathering spawns: one, when a use under way needs peace (\a peaceOpen), nothing else is
    /// \a wanted and no spawn usable in combat is left (\a inCombat). Once the next pack holds the party a broken use could not be repeated.
    constexpr uint32 Reserve(uint32 wanted, uint32 peaceOpen, uint32 inCombat) { return !wanted && peaceOpen == 1 && !inCombat ? 1 : 0; }

    /// Whether the pack carried into the gate's boss is left alone again before it is drawn (\a drawn): what is still to be gathered no longer
    /// needs it drawn (\a gathers, `GathersPack`), because a use that needs peace was broken off.
    constexpr bool LeavesPack(bool opening, bool drawn, bool gathers) { return opening && !drawn && !gathers; }

    /// Whether an opened pack is not struck yet for the gathering uses still \a wanted: the spawns left that can be used in combat (\a inCombat)
    /// are not enough, and one that needs peace is left (\a inPeace), which the pack's fight would close.
    constexpr bool WantsPeace(uint32 wanted, uint32 inPeace, uint32 inCombat) { return inPeace && wanted > inCombat; }

    /// A use that needs peace this near the way the carried pack is drawn along is broken by the pack's blows at random members.
    inline constexpr float PEACE_REACH_YD = 60.0f;
    /// How long after it is engaged a pack strikes a member that does not fight it, at the earliest.
    inline constexpr uint32 PACK_STRIKES_MS = 6000;
    /// A channel whose end the instance's script does not know (`InstanceBotInfo::GetUseLeftMs`) ends by then.
    inline constexpr uint32 PEACE_USE_MS = 18000;
    /// The pack is left alone for such a use no longer than this in all, the member's walk to the spawn included.
    inline constexpr uint32 PEACE_HOLD_MS = 45000;
    /// A pack the puller goes for already is left again only for a use that lasts longer by this, two readings of the carry lane.
    inline constexpr uint32 PEACE_LEAVE_MS = 1000;

    /// The yards a member still walks to (\a x, \a y): what is left of the \a walk under way (its own place first), then the straight way from its end.
    inline float PeaceWalkYd(std::vector<BotPatrolRules::TrackPoint> const& walk, float x, float y)
    {
        float yd = 0.0f;
        for (std::size_t i = 0; i < walk.size(); ++i)
        {
            bool const last = i + 1 == walk.size();
            yd += BotHypot((last ? x : walk[i + 1].X) - walk[i].X, (last ? y : walk[i + 1].Y) - walk[i].Y);
        }
        return yd;
    }

    /// How long a use that needs peace can still last: the member's walk to it (\a walkYd at \a yps), then the channel (\a channelMs), of
    /// which \a usedMs are over.
    constexpr uint32 PeaceLeftMs(float walkYd, float yps, uint32 channelMs, uint32 usedMs)
    {
        uint32 const useMs = channelMs < PEACE_USE_MS ? channelMs : PEACE_USE_MS;
        uint32 const walkMs = walkYd > 0.0f && yps > 0.0f ? uint32(walkYd / yps * 1000.0f) : 0;
        return walkMs + (usedMs < useMs ? useMs - usedMs : 0);
    }

    /// Whether the puller leaves the carried pack alone for a use that needs peace in its reach (\a leftMs, 0: none): the pack's first blow at a
    /// member, \a drawMs of walk and PACK_STRIKES_MS from now, would come before the use ends. \a opening: the puller goes for the pack
    /// already; \a heldMs: how long it has been left alone for such uses. While the end of a use is not \a known, \a leftMs is the shortest it can last:
    /// the puller walks on it, and stands once it is \a atPack.
    constexpr bool HoldsForPeace(uint32 leftMs, uint32 drawMs, bool opening, uint32 heldMs, bool known = true, bool atPack = false)
    {
        return leftMs && heldMs < PEACE_HOLD_MS && (leftMs > drawMs + PACK_STRIKES_MS + (opening ? PEACE_LEAVE_MS : 0) || (!known && atPack));
    }
    /// Whether the puller is as near the carried pack as it may come without striking it: from \a nearestYd it is within \a strikeYd (its ranged pull, the
    /// creatures' notice) by the next reading of the carry lane, a second on.
    constexpr bool AtPack(float nearestYd, float strikeYd, float yps) { return nearestYd <= strikeYd + yps; }

    /// A drawn creature strikes who stands this near the way it is drawn along.
    constexpr float DRAWN_PAST_YD = 15.0f;
    /// Whether the creatures drawn along \a way (the puller's legs, then the place of the fight) come past a member that uses a spawn at (\a x, \a y).
    inline bool DrawnPast(std::vector<BotPatrolRules::TrackPoint> const& way, float x, float y)
    {
        for (std::size_t i = 1; i < way.size(); ++i)
            if (BotDungeonRoute::ApproachCost(way[i - 1].X, way[i - 1].Y, way[i].X, way[i].Y, { { x, y, DRAWN_PAST_YD } }))
                return true;
        return false;
    }
    /// The order the spawns are given in, the lowest first: a spawn beside a creature nobody pulls waits until no free one is to be had, and
    /// a member spends only when no gathering spawn is left for it.
    constexpr uint8 GivenAs(Part part, bool apart) { return part == Part::Spends ? 2 : apart ? 1 : 0; }

    /// The places a spawn at (\a x, \a y) is clicked from, \a reachYd off it and out of the reach of all \a threats, the one farthest from their
    /// reach first. None when no creature reaches the spawn itself: it is clicked beside it.
    inline std::vector<std::pair<float, float>> StandsApart(float x, float y, float reachYd, std::vector<BotDungeonRoute::Threat> const& threats)
    {
        constexpr std::size_t PLACES = 24;
        // Yards between a place and the nearest creature's reach.
        auto const spare = [&threats](float atX, float atY)
        {
            float yd = std::numeric_limits<float>::max();
            for (BotDungeonRoute::Threat const& threat : threats)
                yd = std::min(yd, float(BotHypot(threat.X - atX, threat.Y - atY)) - threat.Radius);
            return yd;
        };
        if (spare(x, y) > 0.0f)
            return {};
        std::vector<std::pair<float, std::pair<float, float>>> found;
        for (std::size_t i = 0; i < PLACES; ++i)
        {
            float const turn = 2.0f * std::numbers::pi_v<float> * float(i) / float(PLACES);
            float const atX = x + reachYd * std::cos(turn), atY = y + reachYd * std::sin(turn);
            if (float const yd = spare(atX, atY); yd > 0.0f)
                found.push_back({ yd, { atX, atY } });
        }
        std::stable_sort(found.begin(), found.end(), [](auto const& a, auto const& b) { return a.first > b.first; });
        std::vector<std::pair<float, float>> places;
        for (auto const& [yd, place] : found)
            places.push_back(place);
        return places;
    }
    struct Errand
    {
        std::size_t Helper = 0;
        std::size_t Site = 0;
        float DetourYd = 0.0f;
    };

    /// The yards a member at (\a x, \a y) walks more than its party when it goes to \a site first and then to the rally point.
    inline float DetourOf(float x, float y, Site const& site, float rallyX, float rallyY)
    {
        return BotHypot(site.X - x, site.Y - y) + BotHypot(rallyX - site.X, rallyY - site.Y) - BotHypot(rallyX - x, rallyY - y);
    }

    /// Whether a member may go to a spawn of \a part over the floor where the straight line wakes something: one gathered while the gate leads
    /// (\a leads), of a carried pack's (\a carries) those that need peace.
    constexpr bool GathersOverFloor(bool leads, bool carries, Part part, bool peace)
    {
        return part == Part::Gathers && (carries ? peace : leads);
    }

    /// Whether the gate leads the party's walk: the puller walks for the gate's spawns (\a walked) and none of the route's pulls
    /// is \a left before its boss. With pulls left the walk goes to the next of them, and the uses are errands beside it.
    constexpr bool GateLeads(bool walked, std::size_t left)
    {
        return walked && !left;
    }

    /// The yards an errand may walk more than its party while the route's pulls lead. A spawn whose guard is up (\a guarded) has
    /// the longer bound \a guardYd: a guard that is not held or beaten to it takes what the spawn gives. Between two pulls
    /// (\a between) a member has the time for \a betweenYd: a spawn passed by is fetched later, while the whole party waits. While a
    /// gather is drawn (\a drawing) a spawn has the short one, because the member is due at the stand, but one due where the party
    /// fought last (\a due, `DueHere`) has the longer: the member is at the stand soon after the puller, and nobody walks back for it.
    constexpr float DetourBound(bool drawing, bool guarded, bool between, float routeYd, float guardYd, float betweenYd, bool due = false)
    {
        if (drawing)
            return due && betweenYd > routeYd ? betweenYd : routeYd;
        float const freeYd = between && betweenYd > routeYd ? betweenYd : routeYd;
        return guarded && guardYd > freeYd ? guardYd : freeYd;
    }

    /// Whether a gathering spawn at (\a x, \a y) is fetched from where the party fought last (\a fought): none of the places it goes to
    /// next (\a later) is nearer to the spawn. Its stage of the route is over once the party leaves that place.
    template <typename Place>
    bool DueHere(float x, float y, Place const& fought, std::vector<Place> const& later)
    {
        float const yd = BotHypot(fought.X - x, fought.Y - y);
        return std::none_of(later.begin(), later.end(), [&](Place const& place) { return BotHypot(place.X - x, place.Y - y) < yd; });
    }

    /// Whether the fight of a route pull ends: the creatures are dead in \a leftSec at the party's damage now (below 0: not known), within
    /// FIGHT_ENDS_SEC, or twice that once it did (\a was), because the damage seen moves.
    inline constexpr float FIGHT_ENDS_SEC = 8.0f;
    constexpr bool FightEnds(bool was, bool fights, float leftSec)
    {
        return fights && leftSec >= 0.0f && leftSec <= (was ? 2.0f : 1.0f) * FIGHT_ENDS_SEC;
    }
    /// Whether a member leaves a fight that ends in \a leftSec for a spawn \a yd away: the fight is over by the time it is there.
    inline constexpr float FIGHT_ENDS_SPARE_SEC = 1.0f;
    constexpr bool LeavesFightEnd(float leftSec, float yd, float yardsPerSec)
    {
        return leftSec <= yd / (yardsPerSec > 1.0f ? yardsPerSec : 1.0f) + FIGHT_ENDS_SPARE_SEC;
    }
    /// ... and whether it goes that far from it: until the fight's last FIGHT_LAST_SEC only to a spawn \a pullerYd or less from the puller, within the
    /// healer's reach. The party's damage falls with the member that leaves and with each creature that dies, so the fight outlasts its estimate.
    inline constexpr float FIGHT_LAST_SEC = 2.0f;
    inline constexpr float FIGHT_LEAVE_YD = 40.0f;
    constexpr bool NearFight(float leftSec, float pullerYd) { return leftSec <= FIGHT_LAST_SEC || pullerYd <= FIGHT_LEAVE_YD; }
    /// Whether a spawn is used in the last seconds of the fight itself: the click is allowed in combat (not \a needsPeace) and the fight stands beside it
    /// (\a pullerYd). The use takes its seconds at either time, and the member goes on to a far spawn as the fight ends.
    constexpr bool UsedInFight(bool needsPeace, float pullerYd) { return !needsPeace && pullerYd <= FIGHT_LEAVE_YD; }
    /// Whether a spawn \a wayYd off the puller's way to the gather it draws and to its stand is fetched meanwhile: the drawn creatures strike every
    /// member, and one beyond the healer's reach has nobody to heal it. One due where the party fought last (\a due) is behind them.
    constexpr bool InDrawReach(float wayYd, bool due) { return due || wayYd <= FIGHT_LEAVE_YD; }
    /// Whether a member on its way to a spawn beyond that comes back: it is \a pullerYd from the puller, and the fight goes on for \a leftSec yet.
    constexpr bool ComesBack(float leftSec, float pullerYd, float spawnPullerYd)
    {
        return spawnPullerYd > FIGHT_LEAVE_YD && pullerYd <= 2.0f * FIGHT_LEAVE_YD && leftSec > FIGHT_ENDS_SEC;
    }
    /// The errand given in a fight that ends: one member at a time (\a away: one is out), the longest way first, because the party waits for that
    /// one the longest; all of them in its last FIGHT_LAST_SEC.
    inline std::vector<Errand> AtFightEnd(std::vector<Errand> errands, std::vector<Helper> const& helpers, std::vector<Site> const& sites, float leftSec, bool away)
    {
        if (leftSec <= FIGHT_LAST_SEC || errands.empty())
            return errands;
        if (away)
            return {};
        auto const yd = [&](Errand const& errand)
        {
            return BotHypot(sites[errand.Site].X - helpers[errand.Helper].X, sites[errand.Site].Y - helpers[errand.Helper].Y);
        };
        return { *std::max_element(errands.begin(), errands.end(), [&](Errand const& a, Errand const& b) { return yd(a) < yd(b); }) };
    }

    /// Whether a spending spawn is left to a member that uses another one first: from there it is at this one sooner than the free member \a yd
    /// away. \a userYd: the way the user has left to its spawn and on to this one; a use takes USE_SEC until the next errand is given.
    inline constexpr float USE_SEC = 6.0f;
    constexpr bool LeftToUser(float yd, float userYd, float yardsPerSec)
    {
        return userYd + USE_SEC * yardsPerSec < yd;
    }

    /// Whether the puller leaves the spawn it walks to (\a pullerYd) to a free member \a memberYd from it: the member is there
    /// \a marginYd of walk sooner.
    constexpr bool LeavesToMember(float pullerYd, float memberYd, float marginYd)
    {
        return memberYd + marginYd <= pullerYd;
    }

    /// Whether a member on its way to a use, \a yd from it, gets no further: it stands since \a stoodMs short of the use, neither
    /// casting nor led by a lane (\a busy). Any free member takes the spawn over.
    constexpr bool StuckOnWay(uint32 stoodMs, uint32 boundMs, float yd, float arriveYd, bool busy)
    {
        return !busy && yd > arriveYd && stoodMs >= boundMs;
    }

    /// Whether a member on its way to a use turns back to its party while the route's pulls lead: during a draw once the way over
    /// the spawn is more than \a routeYd longer than its way to the stand (\a detourYd), and in the fight itself unless it is
    /// within \a atYd of the spawn (\a leftYd).
    constexpr bool TurnsBack(bool drawing, bool fights, float detourYd, float routeYd, float leftYd, float atYd)
    {
        return drawing ? detourYd > routeYd : fights && leftYd > atYd;
    }

    /// Whether the puller's fight is the one its walk to a gate's spawn woke: it \a fights with a spawn \a chosen, none of the route's pulls is
    /// \a left before the boss and no gather is drawn. It stays so until that fight ends (\a was).
    constexpr bool WalkFight(bool was, bool fights, bool chosen, bool drawing, std::size_t left)
    {
        return fights && !drawing && !left && (was || chosen);
    }

    /// Whether the members choose their spawns before the puller chooses its own: it has none, and they were not asked \a sinceMs ago (within
    /// \a everyMs) as the members of a walk the gate leads (\a asWalked).
    constexpr bool MembersFirst(bool chosen, bool asWalked, uint32 sinceMs, uint32 everyMs)
    {
        return !chosen && (!asWalked || sinceMs >= everyMs);
    }

    /// Whether a member at (\a x, \a y) gets to a spawn without waking one of \a threats: straight, or over one point beside the way at most
    /// \a moreYd longer (`BotWayOrders` leads it round). No way is clear of a creature that reaches the spawn itself.
    inline bool ClearWay(float x, float y, float toX, float toY, std::vector<BotDungeonRoute::Threat> const& threats, float moreYd)
    {
        if (!BotDungeonRoute::ApproachCost(x, y, toX, toY, threats))
            return true;
        float const yd = BotHypot(toX - x, toY - y);
        if (moreYd <= 0.0f || yd < 1.0f || BotDungeonRoute::ApproachCost(toX, toY, toX, toY, threats))
            return false;
        float const ux = (toX - x) / yd, uy = (toY - y) / yd;
        for (BotDungeonRoute::Threat const& met : threats)
        {
            if (!BotDungeonRoute::ApproachCost(x, y, toX, toY, { met }))
                continue;
            for (float const side : { 1.0f, -1.0f })
            {
                // Past the creature's reach on this side, where the way passes it.
                float const off = met.Radius + 1.0f;
                float const px = met.X - uy * off * side, py = met.Y + ux * off * side;
                if (BotHypot(px - x, py - y) + BotHypot(toX - px, toY - py) <= yd + moreYd
                    && !BotDungeonRoute::ApproachCost(x, y, px, py, threats) && !BotDungeonRoute::ApproachCost(px, py, toX, toY, threats))
                    return true;
            }
        }
        return false;
    }

    /// Whether a member may have an errand to a spawn \a spawnPullerYd from the puller. The healer goes to one from which it still reaches the puller
    /// (\a healYd): the next pull begins while the errands are walked. A spawn on the party's way it uses when the puller is there.
    constexpr bool ErrandInReach(bool healer, float spawnPullerYd, float healYd) { return !healer || spawnPullerYd <= healYd; }

    /// The health from which a member is sent off for a use.
    inline constexpr float ERRAND_HEALTH_PCT = 70.0f;
    /// Harmful effects that take this share of a member's maximum health before they end need the healer.
    inline constexpr float HARMED_LOSS_PCT = 20.0f;

    /// Whether a member with harmful effects on it (\a lossPct of its maximum health still to come) stays in the healer's reach (\a healYd): not at
    /// a place \a placeHealerYd from the healer.
    constexpr bool StaysForHeal(float lossPct, float placeHealerYd, float healYd) { return lossPct >= HARMED_LOSS_PCT && placeHealerYd > healYd; }

    /// Whether a member is sent off for a use at a place \a placeHealerYd from the healer.
    constexpr bool FitForErrand(float healthPct, float lossPct, float placeHealerYd, float healYd)
    {
        return healthPct >= ERRAND_HEALTH_PCT && !StaysForHeal(lossPct, placeHealerYd, healYd);
    }

    /// Whether a use that calls a creature (\a calls) is given now: once the gate \a leads the walk nothing is left to wait for, and
    /// before that when the projected fight with the creature in it \a fits the party. Any other use is given at its own timing.
    constexpr bool CallsNow(bool calls, bool leads, bool fits)
    {
        return !calls || leads || fits;
    }

    /// What is done about the creature at a spawn (its guard) before the use: nothing, it is held under a crowd control first, it
    /// is fought with the pack, or the use waits.
    enum class GuardStep : uint8 { Use, Hold, Fight, Wait };
    /// \a up: the guard lives and fights nobody of the party. \a held: its control stands. \a canHold: a member can hold it. With
    /// nobody to hold it, the use is given as one that calls a creature is (`CallsNow`).
    constexpr GuardStep GuardStepOf(bool up, bool held, bool canHold, bool leads, bool fits)
    {
        return !up || held ? GuardStep::Use : canHold ? GuardStep::Hold : CallsNow(true, leads, fits) ? GuardStep::Fight : GuardStep::Wait;
    }

    /// How long a guard's control must last: the walk of \a yd to the spawn, the use, and the way out of its reach.
    constexpr uint32 GuardHoldMs(float yd, float yardsPerSec, uint32 useMs, uint32 leaveMs)
    {
        return uint32(yd / (yardsPerSec > 1.0f ? yardsPerSec : 1.0f) * 1000.0f) + useMs + leaveMs;
    }

    /// The second a called creature joins the party's fight: its user walks \a toYd to the spawn, uses it for \a useSec and
    /// brings the creature \a backYd to the party.
    constexpr double CalledArriveSec(double toYd, double useSec, double backYd, double yardsPerSec)
    {
        return (toYd + backYd) / (yardsPerSec > 1.0 ? yardsPerSec : 1.0) + useSec;
    }

    /// What a spawn's use wakes: nothing, a creature the route leaves out, or the pack carried into the gate's boss (the two
    /// can stand together: the carried pack decides).
    enum class Wakes : uint8 { Nothing, OffRoute, Carried };

    /// The puller's order over the spawns, the lowest first. It gathers before it spends: the members spend while it leads on. A
    /// spawn the carried pack stands at comes last, because its use would fight that pack away from its boss; the pack's own
    /// gather frees it. A creature off the route beside a gathering spawn is no rank of its own: its fight is part of the trip
    /// (`Quickest`), as are the fights on a longer way to a free spawn. A use without a stage has no trip and leaves it for later.
    constexpr uint8 PickRank(Part part, Wakes wakes)
    {
        if (wakes == Wakes::Carried)
            return 3;
        if (part == Part::Spends)
            return 2;
        return part == Part::Any && wakes == Wakes::OffRoute ? 1 : 0;
    }

    /// The puller's trip over a gathering spawn to the place the gathered is spent at: its yards, and the seconds the party fights
    /// what the ways and the spawn wake. \a Cost: what the walk to the spawn wakes takes from the party, in percent of its health.
    struct Trip
    {
        float Yd = 0.0f;
        double FightSec = 0.0;
        uint32 Cost = 0;
        double Sec(double yardsPerSec) const { return Yd / (yardsPerSec > 1.0 ? yardsPerSec : 1.0) + FightSec; }
    };

    /// How much longer than projected the fight of a trip lasts whose spawn a creature off the route stands at: it begins with the puller at
    /// the spawn and the members at spawns of their own.
    inline constexpr double GUARD_FIGHT = 2.0;
    constexpr double TripFightSec(double projectedSec, Wakes wakes) { return wakes == Wakes::OffRoute ? projectedSec * GUARD_FIGHT : projectedSec; }

    /// Trips this many seconds apart take as long: the projected fights are no more exact.
    inline constexpr double TRIP_EVEN_SEC = 15.0;

    /// The index of the trip of the lowest cost among those within `TRIP_EVEN_SEC` of the quickest, the quicker of two that cost the same,
    /// the first among equals (`trips.size()` for none).
    inline std::size_t Quickest(std::vector<Trip> const& trips, double yardsPerSec)
    {
        double quickest = 0.0;
        for (std::size_t i = 0; i < trips.size(); ++i)
            quickest = i ? std::min(quickest, trips[i].Sec(yardsPerSec)) : trips[i].Sec(yardsPerSec);
        std::size_t best = trips.size();
        for (std::size_t i = 0; i < trips.size(); ++i)
        {
            double const sec = trips[i].Sec(yardsPerSec);
            if (sec > quickest + TRIP_EVEN_SEC)
                continue;
            if (best == trips.size() || trips[i].Cost < trips[best].Cost || (trips[i].Cost == trips[best].Cost && sec < trips[best].Sec(yardsPerSec)))
                best = i;
        }
        return best;
    }

    /// Whether the puller leaves the gathering spawn it would go to, whose trip costs a fight of \a fightSec: the members have a \a clear way
    /// to as many others as are still \a wanted, so the fight gives the gate nothing. Beside a clear one count those the pack \a carried into
    /// the boss stands at: its gather, which comes next, frees them.
    constexpr bool LeavesFight(double fightSec, uint32 clear, uint32 wanted, uint32 carried = 0)
    {
        return fightSec > 0.0 && wanted && clear && clear + carried >= wanted;
    }

    /// The fights of the creatures at \a places: those within \a linkYd of one another, over any number of steps, are one fight. Each
    /// is the indices of its creatures.
    template <typename Place>
    std::vector<std::vector<std::size_t>> Fights(std::vector<Place> const& places, float linkYd)
    {
        std::vector<std::vector<std::size_t>> fights;
        std::vector<bool> placed(places.size());
        for (std::size_t first = 0; first < places.size(); ++first)
        {
            if (placed[first])
                continue;
            placed[first] = true;
            std::vector<std::size_t> fight{ first };
            for (std::size_t k = 0; k < fight.size(); ++k)
                for (std::size_t i = 0; i < places.size(); ++i)
                    if (!placed[i] && BotHypot(places[i].X - places[fight[k]].X, places[i].Y - places[fight[k]].Y) <= linkYd)
                    {
                        placed[i] = true;
                        fight.push_back(i);
                    }
            fights.push_back(std::move(fight));
        }
        return fights;
    }

    /// The spawns the puller chooses from: those of the lowest rank.
    inline std::vector<std::size_t> LowestRanked(std::vector<uint8> const& ranks)
    {
        std::vector<std::size_t> out;
        if (ranks.empty())
            return out;
        uint8 const lowest = *std::min_element(ranks.begin(), ranks.end());
        for (std::size_t i = 0; i < ranks.size(); ++i)
            if (ranks[i] == lowest)
                out.push_back(i);
        return out;
    }

    /// Whether the gathering uses still wanted need a fight of their own before the gate's boss: neither the \a free spawns nor the
    /// \a carried ones (freed by the carried pack's gather) are enough. The spending uses wait for it: the members fight.
    constexpr bool FightAhead(uint32 gathers, uint32 free, uint32 carried)
    {
        return gathers > free + carried;
    }

    /// Whether a creature that attacks a member on its way to a use holds it: a \a sessile one stays where it is, and the walk leaves it.
    constexpr bool HoldsUser(bool alive, bool sessile) { return alive && !sessile; }

    /// Whether a spawn is given to a member while the fight the walk to it woke lasts (\a walkFight): not one a creature already kept a member
    /// from in that fight (\a brokenOff), which would keep the next one from it too, away from tank and healer.
    constexpr bool GivenInWalkFight(bool walkFight, bool brokenOff) { return !walkFight || !brokenOff; }

    /// How far from the puller a member on an errand has left its party's fight.
    inline constexpr float ERRAND_APART_YD = 30.0f;
    /// Whether a member attacks a creature by itself: one on an errand (\a errand) \a pullerYd from the puller leaves alone what fights
    /// others and only defends itself (\a onMember), so what it struck carries nothing past creatures nobody has pulled.
    constexpr bool AttacksOnErrand(bool errand, float pullerYd, bool onMember) { return !errand || pullerYd <= ERRAND_APART_YD || onMember; }

    /// Whether a member is free for a use: it fights nothing but what is left of the last pack, or the puller holds the pack
    /// carried into the gate's boss (\a carries) and no creature that holds it (`HoldsUser`) attacks the member.
    constexpr bool FreeInFight(bool fights, bool carries, bool attacked)
    {
        return !fights || (carries && !attacked);
    }

    /// Whether the pack carried into the gate's boss is gathered before the gate opens: \a gathers more gathering uses are
    /// wanted, the way to none of the spawns left is \a clear, and the pack stands \a beside as many (they are used while the puller draws it
    /// off them); with nothing left to gather the boss wakes as soon as the uses are spent.
    constexpr bool GathersPack(uint32 gathers, uint32 clear, uint32 beside)
    {
        return !gathers || (!clear && beside >= gathers);
    }

    /// Shares the spawns out, one for each helper: the damage dealers first, then the next rank; within a rank the pair with
    /// the shortest way over the spawn to the rally point, the use's length counted as way (`Site::UseYd`), the nearer spawn among equals, in the order of `GivenAs`: what is gathered is spent
    /// in one visit, by those that are done. Where the spawns a member can use in combat are not enough, the missing ones are given first, out of
    /// those that need peace: the next fight closes them. At most \a gathers and \a spends
    /// spawns of each part, and no detour over \a maxDetourYd (0: no bound).
    inline std::vector<Errand> ShareOut(std::vector<Helper> const& helpers, std::vector<Site> const& sites, float rallyX, float rallyY,
        uint32 gathers, uint32 spends, float maxDetourYd)
    {
        std::vector<Errand> errands;
        std::vector<bool> busy(helpers.size()), taken(sites.size());
        uint32 const inCombat = uint32(std::count_if(sites.begin(), sites.end(), [](Site const& site)
            { return site.Of == Part::Gathers && !site.Peace && std::find(site.Clear.begin(), site.Clear.end(), true) != site.Clear.end(); }));
        uint32 peaceFirst = gathers > inCombat ? gathers - inCombat : 0;
        auto const orderOf = [&peaceFirst](Site const& site)
        {
            return int32(GivenAs(site.Of, site.Apart)) - (peaceFirst && site.Peace && site.Of == Part::Gathers ? 10 : 0);
        };
        for (uint8 rank = 0; rank <= 2; ++rank)
            while (true)
            {
                bool found = false;
                Errand best;
                float bestTrip = 0.0f, bestYd = 0.0f;
                for (std::size_t h = 0; h < helpers.size(); ++h)
                {
                    if (busy[h] || helpers[h].Rank != rank)
                        continue;
                    for (std::size_t i = 0; i < sites.size(); ++i)
                    {
                        Site const& site = sites[i];
                        if (taken[i] || !(site.Of == Part::Gathers ? gathers : site.Of == Part::Spends ? spends : 0)
                            || h >= site.Clear.size() || !site.Clear[h])
                            continue;
                        float const detour = DetourOf(helpers[h].X, helpers[h].Y, site, rallyX, rallyY);
                        float const bound = site.MaxDetourYd > 0.0f ? site.MaxDetourYd : maxDetourYd;
                        if (bound > 0.0f && detour > bound)
                            continue;
                        float const yd = BotHypot(site.X - helpers[h].X, site.Y - helpers[h].Y);
                        float const trip = yd + site.UseYd + BotHypot(rallyX - site.X, rallyY - site.Y);
                        int32 const given = orderOf(site);
                        int32 const bestGiven = found ? orderOf(sites[best.Site]) : given;
                        if (given > bestGiven)
                            continue;
                        if (found && given == bestGiven && (trip > bestTrip + 0.5f || (trip > bestTrip - 0.5f && yd >= bestYd)))
                            continue;
                        found = true;
                        best = { h, i, detour };
                        bestTrip = trip;
                        bestYd = yd;
                    }
                }
                if (!found)
                    break;
                busy[best.Helper] = true;
                taken[best.Site] = true;
                if (peaceFirst && sites[best.Site].Peace)
                    --peaceFirst;
                --(sites[best.Site].Of == Part::Gathers ? gathers : spends);
                errands.push_back(best);
            }
        return errands;
    }

    /// \a threats with every reach shorter by \a yd.
    template <typename Threat>
    std::vector<Threat> Without(std::vector<Threat> threats, float yd)
    {
        for (Threat& threat : threats)
            threat.Radius = std::max(0.0f, threat.Radius - yd);
        return threats;
    }

    /// The yards the puller at \a from still walks until it has drawn the last pack that stands at a spawn: along \a legs, the packs it draws in turn, to the
    /// last of them that \a takes one from there, less the \a reachYd it draws that one over. Beyond any walk when no leg does.
    inline float DrawnOffYd(std::pair<float, float> const& from, std::vector<std::pair<float, float>> const& legs, std::vector<bool> const& takes, float reachYd)
    {
        float yd = 0.0f, last = -1.0f;
        std::pair<float, float> at = from;
        for (std::size_t i = 0; i < legs.size(); ++i)
        {
            yd += BotHypot(legs[i].first - at.first, legs[i].second - at.second);
            at = legs[i];
            if (takes[i])
                last = yd;
        }
        return last < 0.0f ? std::numeric_limits<float>::max() : std::max(0.0f, last - reachYd);
    }

    /// How long a use of its own may take: twice the walk of \a yd at \a yardsPerSec, and \a useMs.
    constexpr uint32 ErrandBoundMs(float yd, float yardsPerSec, uint32 useMs)
    {
        return uint32(yd / (yardsPerSec > 1.0f ? yardsPerSec : 1.0f) * 2000.0f) + useMs;
    }
}

#endif // TRINITYCORE_BOT_GATE_RULES_H
