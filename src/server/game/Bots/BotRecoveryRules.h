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

#ifndef TRINITYCORE_BOT_RECOVERY_RULES_H
#define TRINITYCORE_BOT_RECOVERY_RULES_H

#include "Define.h"
#include "ObjectGuid.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <deque>
#include <initializer_list>
#include <vector>

/// The death and wipe recovery decisions of a dungeon run (`BotRecoveryOrders`), on plain values so they are tested
/// offline: the wipe latch, a dead member's release or wait, the cleared route the party walked, the run-back along it, the regroup
/// point and the resume test.
namespace BotRecoveryRules
{
    /// Milliseconds from \a from to \a to on the server's wrapping millisecond clock.
    constexpr uint32 Since(uint32 from, uint32 to) { return to - from; }

    /// One death inside the wipe window.
    struct Death
    {
        uint32 AtMs = 0;
        ObjectGuid Member;
    };

    /// A member that lives again fights on: its deaths no longer count towards a wipe.
    inline void ForgetDeaths(std::deque<Death>& deaths, ObjectGuid const& member)
    {
        std::erase_if(deaths, [&](Death const& death) { return death.Member == member; });
    }

    /// Drops the deaths older than \a windowMs at \a nowMs (0 stands for 1: a stamp is never 0); no window keeps them all.
    inline void PruneDeaths(std::deque<Death>& deaths, uint32 nowMs, int32 windowSeconds)
    {
        if (windowSeconds <= 0)
            return;
        uint32 const windowMs = uint32(windowSeconds) * 1000u;
        while (!deaths.empty() && Since(deaths.front().AtMs, nowMs ? nowMs : 1) > windowMs)
            deaths.pop_front();
    }

    /// Whether the party is wiped: \a wipeDeaths members (half a raid when that is more) are dead now, or died inside the
    /// window and were not raised. A party of fewer than three never latches.
    constexpr bool Wiped(uint32 members, uint32 deadNow, uint32 windowDeaths, int32 wipeDeaths)
    {
        if (wipeDeaths <= 0 || members < 3)
            return false;
        uint32 const half = members / 2;
        uint32 const threshold = members > 5 && half > uint32(wipeDeaths) ? half : uint32(wipeDeaths);
        return deadNow >= threshold || windowDeaths >= threshold;
    }

    /// Whether a wiped run ends: too long in the wipe, or too many wipes (a bound of 0 is none).
    enum class WipeEnd : uint8 { Recovers, OutOfTime, OutOfWipes };
    constexpr WipeEnd WipeEndOf(uint32 inWipeMs, uint32 wipes, int32 recoverySeconds, int32 maxRecoveries)
    {
        if (maxRecoveries > 0 && wipes > uint32(maxRecoveries))
            return WipeEnd::OutOfWipes;
        return recoverySeconds > 0 && inWipeMs >= uint32(recoverySeconds) * 1000u ? WipeEnd::OutOfTime : WipeEnd::Recovers;
    }

    /// Whether the recovery owns a member's movement and target: a wipe in a boss encounter disengages every member; else a
    /// member with a run-back or regroup order, while it does not fight. \a fights is the recovery's own test, not the combat
    /// flag: a far summon that keeps the flag up leaves the member with nothing to fight.
    constexpr bool OwnsMember(bool wipe, bool encounter, bool ordered, bool fights)
    {
        return (wipe && encounter) || (ordered && !fights);
    }

    /// A living member as the walk to a member that fights on its way back, or stands before a pack there (`NeedsEscort`), reads it.
    struct JoinView
    {
        bool Encounter = false;         // a boss encounter is in progress: its room is shut, and who fights in it is no straggler
        bool TankGoes = false;          // the party's tank lives and goes too, or is the one that fights
        bool RunsBack = false;          // the member runs back itself: the route leads it there
        bool Fights = false;
        bool Joins = false;             // it is on that walk already
        float FighterYd = -1.0f;        // to the nearest member that fights or is stopped on its way back (negative: none)
    };

    /// The walk begins from this far off, and ends where the assist takes the fight over.
    constexpr float JOIN_FROM_YD = 40.0f;
    constexpr float JOIN_TO_YD = 25.0f;

    /// Whether the member goes to a fight of its party on the way back from a release. One that waited at the regroup point for a member
    /// that a pack stopped on the way would wait until that member has died to it.
    constexpr bool JoinsFight(JoinView const& view)
    {
        return !view.Encounter && view.TankGoes && !view.RunsBack && !view.Fights
            && view.FighterYd > (view.Joins ? JOIN_TO_YD : JOIN_FROM_YD);
    }

    /// A creature of the wiped fight as a run-back sees it.
    struct WipedCreature
    {
        bool Alive = false;
        bool InCombat = false;
        bool Evading = false;           // it walks home
        bool Moving = false;
        bool MemberNear = false;        // a living member stands within its reach
        bool Updated = true;            // a player stands near enough that the map updates it
    };

    /// Whether the map updates a creature whose nearest player is \a playerYd away (negative: none): only what stands within the map's
    /// visibility range \a rangeYd of a player moves. One on its way home farther off stands still, evading, until a player comes near.
    constexpr bool MapUpdates(float playerYd, float rangeYd) { return playerYd >= 0.0f && playerYd <= rangeYd; }

    /// The range a creature on its way home holds a run-back within: \a rangeYd for a member that waits, less for one whose wait has ended
    /// (\a released). Its first steps would otherwise bring the creature back into the range and stop it again, tick by tick.
    constexpr float RUN_BACK_GOES_YD = 20.0f;
    constexpr float HoldRangeYd(float rangeYd, bool released) { return released ? rangeYd - RUN_BACK_GOES_YD : rangeYd; }

    /// Whether the creature still has to go home before the party runs back. One that stands in combat with no living member
    /// near does not: its combat is with members it cannot come to (a summon that never moves), and no wait ends it. Neither does one
    /// the map does not update: it walks on only when the party comes nearer, and is home before the party is there.
    constexpr bool StillResets(WipedCreature const& c)
    {
        return c.Alive && c.Updated && (c.Evading || (c.InCombat && (c.Moving || c.MemberNear)));
    }

    /// A creature of the fight this near the revival point is on a member the moment it stands up.
    constexpr float REVIVAL_FIGHT_YD = 50.0f;

    /// ... and one a living member still fights is so within this: farther off neither sees the other.
    constexpr float REVIVAL_SIGHT_YD = 120.0f;

    /// Whether a creature \a pointYd from the revival point endangers a member that stands up there: a living member still fights it
    /// within REVIVAL_SIGHT_YD (the creature turns to the member that stood up when the last fighter dies); it still
    /// fights or walks home within REVIVAL_FIGHT_YD; or it stands where its aggro radius \a aggroYd reaches the point. A pack that
    /// went home does not.
    constexpr bool ThreatensRevival(WipedCreature const& c, float pointYd, float aggroYd)
    {
        if (!c.Alive)
            return false;
        bool const fought = c.InCombat && !c.Evading && c.MemberNear;
        return (fought && pointYd <= REVIVAL_SIGHT_YD) || (pointYd <= REVIVAL_FIGHT_YD && StillResets(c)) || (!c.Evading && pointYd <= aggroYd);
    }

    /// A member's attacker is a fight of the recovery's when it stands within \a reachYd, or comes from within twice that. One
    /// farther off that holds the member in combat (a boss whose combat pulse took in a member at the entrance) is none: there is
    /// nothing to fight there.
    constexpr bool AttackerFights(float yd, bool moves, float reachYd) { return yd <= reachYd || (moves && yd <= 2.0f * reachYd); }

    /// What a wipe's run-back waits for at the place the member stood up.
    enum class RunBackWait : uint8 { None, MembersFight, PackResets, EncounterEnds, MembersDown };
    inline char const* RunBackWaitName(RunBackWait wait)
    {
        switch (wait)
        {
            case RunBackWait::None:          return "none";
            case RunBackWait::MembersFight:  return "members_fight";
            case RunBackWait::PackResets:    return "pack_resets";
            case RunBackWait::EncounterEnds: return "encounter_ends";
            case RunBackWait::MembersDown:   return "members_down";
        }
        return "?";
    }

    struct RunBackView
    {
        bool Encounter = false;         // a boss encounter of the instance is still in progress
        bool PackResets = false;        // a creature `StillResets`
        bool MembersFight = false;      // a living member fights
        bool MembersDown = false;       // a member has not stood up yet
        uint32 SinceWipeMs = 0;
    };

    struct RunBackBounds
    {
        uint32 FightMs = 45000;         // a lone tank can hold a trash pack for minutes: the others then come back together
        uint32 ResetMs = 90000;
        uint32 EncounterMs = 180000;    // a boss that never goes home does not hold the party for good
        uint32 DownMs = 90000;
    };

    /// Whether a wiped party's members wait where they stood up before they run back, each reason up to its own bound from the
    /// wipe's call. The members run back together: one by one each walks alone into what is still fighting.
    constexpr RunBackWait WaitBeforeRunBack(RunBackView const& view, RunBackBounds const& bounds = {})
    {
        if (view.Encounter && view.SinceWipeMs < bounds.EncounterMs)
            return RunBackWait::EncounterEnds;
        if (view.PackResets && view.SinceWipeMs < bounds.ResetMs)
            return RunBackWait::PackResets;
        if (view.MembersFight && view.SinceWipeMs < bounds.FightMs)
            return RunBackWait::MembersFight;
        return view.MembersDown && view.SinceWipeMs < bounds.DownMs ? RunBackWait::MembersDown : RunBackWait::None;
    }

    /// Whether a member that stood up after a death that is no wipe waits where it is for the others: its party's fight is not held (\a held: it goes on
    /// with a tank and a healer, the member itself counted as the one it is), and a member is still down or fights. They go back together: each that
    /// comes alone meets the creatures of the lost fight alone.
    constexpr RunBackWait WaitsForOthers(bool held, bool membersDown, bool membersFight, uint32 waitedMs, RunBackBounds const& bounds = {})
    {
        if (held)
            return RunBackWait::None;
        if (membersFight && waitedMs < bounds.FightMs)
            return RunBackWait::MembersFight;
        return membersDown && waitedMs < bounds.DownMs ? RunBackWait::MembersDown : RunBackWait::None;
    }

    /// What a dead member does: wait for a battle resurrection (an encounter is in progress and a living member holds
    /// one ready with a charge left), wait for a resurrection after the fight (a living carrier of a resurrection is in
    /// reach), wait as a corpse for the boss encounter to end (a kill, or the boss's reset once nobody on the map is left
    /// alive), wait for the wiped fight to end and its creatures to leave the revival point, or release to the instance's entrance and run back.
    enum class DeathCall : uint8 { WaitBattleRes, WaitRes, Release, WaitEncounterEnd, WaitRevivalClear };
    inline char const* DeathCallName(DeathCall call)
    {
        switch (call)
        {
            case DeathCall::WaitBattleRes:    return "wait_battle_res";
            case DeathCall::WaitRes:          return "wait_res";
            case DeathCall::Release:          return "release";
            case DeathCall::WaitEncounterEnd: return "wait_encounter_end";
            case DeathCall::WaitRevivalClear: return "wait_revival_clear";
        }
        return "?";
    }

    struct DeathView
    {
        bool Wipe = false;              // the run's wipe latch is on (enough of the party is dead)
        bool AllDead = false;           // no living member of the party is on the map
        bool Encounter = false;         // a boss encounter of the instance is in progress
        bool Keystone = false;          // a keystone run's shared battle resurrection charges apply (the whole dungeon)
        uint32 Charges = 0;             // the instance's battle resurrection charges
        bool BattleResReady = false;    // a living member carries a battle resurrection off cooldown
        bool Carrier = false;           // a living member in reach carries a resurrection
        bool PartyInCombat = false;     // a living member is in combat
        bool ChargeKept = false;        // the plan keeps the charge from this death (`BotBattleResRules::CallOf`)
        bool RaiserComes = false;       // a member walks to the corpse to raise it, or casts on it
        bool FightEnds = false;         // the fight is about to end: the carrier raises the member after it
        uint32 DeadMs = 0;              // how long the member has been dead
        bool RevivalThreatened = false; // a creature `ThreatensRevival`
        uint32 LastDeathMs = 0;         // how long ago the last of the party's dead died: the same for each of them
        uint32 OutOfCombatMs = 0;       // how long the living party has been out of combat (0 while in combat)
        float RunBackSec = -1.0f;       // the way back from the release point to the corpse (< 0: not known)
        bool WayShut = false;           // a creature nobody has pulled stands where its reach covers that way (`RouteShut`)
        float CarrierYd = 0.0f;         // from the nearest living carrier to the corpse
    };

    /// A party walks back to a corpse this fast, its turns and the mount-less start included.
    constexpr float WALK_TO_CORPSE_YD_S = 5.0f;

    /// How long after the fight a corpse waits for the raise of a carrier \a carrierYd away: \a baseMs for the cast, and the walk to it.
    constexpr uint32 CarrierComesMs(uint32 baseMs, float carrierYd)
    {
        return baseMs + (carrierYd > 0.0f ? uint32(carrierYd / WALK_TO_CORPSE_YD_S * 1000.0f) : 0u);
    }

    /// Which of the dead the party goes to: \a at, the one it goes to already, while that one is down; else the nearest by \a yards.
    /// The number of the dead when there are none.
    inline std::size_t CorpseToRaise(std::vector<float> const& yards, std::size_t at)
    {
        if (at < yards.size())
            return at;
        return std::size_t(std::min_element(yards.begin(), yards.end()) - yards.begin());
    }

    /// Whether the party's point is set to where its tank stands, nobody being down: once the fight is over, or in it for a member on its way
    /// back (\a runsBack), whose own place of death is where nobody is. While one runs the point follows a tank that went \a tankYd from it.
    constexpr float POINT_FOLLOWS_YD = 30.0f;
    constexpr bool PointsAtTank(bool atTank, bool partyInCombat, bool runsBack, float tankYd)
    {
        return atTank ? runsBack && tankYd > POINT_FOLLOWS_YD : !partyInCombat || runsBack;
    }

    /// What a run-back does with its walk when creatures nobody has pulled stand before it. The way lane leads it round them; where that lane
    /// holds it (\a laneHolds) there is no way round, and it stays there, past the lane's own bound, while its walk would still wake one (\a wakes).
    constexpr bool StandsBefore(bool laneHolds, bool stands, bool wakes) { return laneHolds || (stands && wakes); }

    /// The party comes for a member that has stood before such creatures this long: a way round found meanwhile needs nobody.
    constexpr uint32 ESCORT_AFTER_MS = 3000;
    constexpr bool NeedsEscort(uint32 standsMs, bool partyInCombat) { return !partyInCombat && standsMs >= ESCORT_AFTER_MS; }

    /// Whether a corpse is the wipe's while its latch is on (\a wipe): one of a member that stood up from it and died once more (\a again)
    /// while most of the party lives is a death in a fight, raised or released as in any other.
    constexpr bool CountsAsWipe(bool wipe, bool again, uint32 living, uint32 dead) { return wipe && !(again && living > dead); }

    struct DeathConfig
    {
        uint32 ResWaitMs = 90000;       // a carrier's wait is bounded by this from the death
        uint32 ResAfterCombatMs = 20000; // and by this from the end of the fight (the carrier raises out of combat)
        uint32 EncounterHoldMs = 180000; // a corpse waits for a boss encounter's end at most this long from the death (a wipe: the party's last)
        uint32 RevivalHoldMs = 45000;   // a wipe's corpses wait for a clear revival point at most this long from the party's last death
        uint32 RevivalFightMs = 180000; // and for the end of a living member's fight at most this long
        uint32 FightBattleResMs = 45000; // a corpse of a keystone fight waits this long for a ready battle resurrection with a charge
        uint32 FightResMs = 30000;      // ... and this long, from the death, for a charge to come back or the fight to end
        uint32 CarrierFightMs = 180000; // a corpse of a keystone fight with a long way back waits this long for a carrier to raise it after the fight
        float FightRunBackSec = 30.0f;  // a keystone fight's corpse with no battle resurrection releases for a way back this short
    };

    /// The dead member's call. In a boss encounter the corpse stays a corpse until the encounter ends: a dungeon boss's
    /// combat pulse engages every living player on the map, so a member released to the entrance is in the fight again
    /// the moment it stands up there, holds the boss in combat after the rest of the party died, and runs back alone into
    /// it. Before a wipe a ready battle resurrection with a charge is waited for instead. Once the last living member
    /// dies (or disengages) the boss resets, the encounter ends and the corpses release together; a corpse dead longer
    /// than `EncounterHoldMs` in an encounter releases (a carrier's resurrection after the fight is still waited for).
    /// Out of an encounter a wipe (the latch, or nobody left standing) releases everyone together once no
    /// creature `ThreatensRevival`, at the latest `RevivalHoldMs` after the party's last death. While a living member fights on they wait for that
    /// fight's end, wherever it is, at most `RevivalFightMs`: they would wait for it at the entrance as well (`WaitBeforeRunBack`), and a spell
    /// that strikes the whole map kills them there again. A carrier is waited
    /// for up to `ResWaitMs` from the death and `ResAfterCombatMs` past the fight's end. In a keystone run a member of any
    /// role that dies in a trash fight waits up to `FightBattleResMs` for the battle resurrection (`ResWaitMs` while its raiser is on the way) while a charge and a ready one are
    /// there (the plan raises tank, healer, damage dealer in that order); with none, it releases when the way back from the
    /// checkpoint is short enough to rejoin the fight (`FightRunBackSec`). A long way back leads a lone member past creatures its party
    /// slipped by: it waits for a carrier up to `CarrierFightMs`, and releases after `FightResMs` only where no carrier lives. The party pulls nothing
    /// new until it is back. A short way back that a standing creature's reach covers (`WayShut`) counts as a long one. A member whose fight is about to
    /// end waits for the carrier, after the fight for its walk as well (`CarrierComesMs`), and for a cast that is under way.
    inline DeathCall DecideDeath(DeathView const& view, DeathConfig const& config = {})
    {
        if (view.Encounter)
        {
            if (!view.Wipe && !view.AllDead && view.BattleResReady && view.Charges > 0 && !view.ChargeKept)
                return DeathCall::WaitBattleRes;
            // A wiped party's corpses are held together, from its last death: one released before the others stands at the
            // entrance in the fight, and the boss turns to it.
            if ((view.Wipe || view.AllDead ? view.LastDeathMs : view.DeadMs) < config.EncounterHoldMs)
                return DeathCall::WaitEncounterEnd;
            return view.Carrier && !view.Wipe && !view.AllDead ? DeathCall::WaitRes : DeathCall::Release;
        }
        if (view.Wipe || view.AllDead)
        {
            bool const fights = view.PartyInCombat && !view.AllDead;
            return (fights || view.RevivalThreatened) && view.LastDeathMs < (fights ? config.RevivalFightMs : config.RevivalHoldMs)
                ? DeathCall::WaitRevivalClear : DeathCall::Release;
        }
        // A member that died after the fight has its whole wait: it counts from the later of the two.
        uint32 const calmMs = std::min(view.OutOfCombatMs, view.DeadMs);
        uint32 const afterFightMs = CarrierComesMs(config.ResAfterCombatMs, view.Keystone ? view.CarrierYd : 0.0f);
        if (view.Keystone && view.PartyInCombat)
        {
            if (view.BattleResReady && view.Charges > 0 && !view.ChargeKept
                && view.DeadMs < (view.RaiserComes ? config.ResWaitMs : config.FightBattleResMs))
                return DeathCall::WaitBattleRes;
            if ((view.FightEnds || (view.RaiserComes && view.DeadMs < config.CarrierFightMs)) && view.Carrier)
                return DeathCall::WaitRes;
            if (view.RunBackSec >= 0.0f && view.RunBackSec <= config.FightRunBackSec && !(view.WayShut && view.Carrier && view.DeadMs < config.CarrierFightMs))
                return DeathCall::Release;
            if (view.Carrier && view.DeadMs < config.CarrierFightMs)
                return DeathCall::WaitRes;
            if (view.DeadMs >= config.FightResMs)
                return DeathCall::Release;
        }
        if (!view.Carrier)
            return DeathCall::Release;
        if (view.RaiserComes && view.DeadMs < config.CarrierFightMs)
            return DeathCall::WaitRes;
        if (view.DeadMs >= config.ResWaitMs && !(view.Keystone && !view.PartyInCombat && calmMs < afterFightMs))
            return DeathCall::Release;
        if (!view.PartyInCombat && calmMs >= afterFightMs)
            return DeathCall::Release;
        return DeathCall::WaitRes;
    }

    using Point = std::array<float, 3>;

    inline float Dist(Point const& a, float x, float y, float z)
    {
        float const dx = a[0] - x;
        float const dy = a[1] - y;
        float const dz = a[2] - z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    /// Extends the cleared route with the leader's position when it stands at least \a stepYd from the route's last point,
    /// up to \a cap points. Returns true when the point was added.
    inline bool RouteAppend(std::vector<Point>& route, float x, float y, float z, float stepYd, std::size_t cap)
    {
        if (!route.empty() && Dist(route.back(), x, y, z) < stepYd)
            return false;
        if (route.size() >= cap)
            return false;
        route.push_back({ x, y, z });
        return true;
    }

    /// The route point nearest (x, y, z), or route.size() for an empty route.
    inline std::size_t NearestIndex(std::vector<Point> const& route, float x, float y, float z)
    {
        std::size_t best = route.size();
        float bestYd = 0.0f;
        for (std::size_t i = 0; i < route.size(); ++i)
        {
            float const d = Dist(route[i], x, y, z);
            if (best == route.size() || d < bestYd)
            {
                best = i;
                bestYd = d;
            }
        }
        return best;
    }

    /// Consecutive route points further apart than this are a hop, not a walked step: the leader crossed a nav link (a
    /// gameobject's teleport, a drop, a jump) between them.
    constexpr float ROUTE_HOP_YD = 20.0f;

    /// The route index one step from \a at toward \a goal.
    inline std::size_t RouteStep(std::size_t at, std::size_t goal)
    {
        return at < goal ? at + 1 : (at > goal ? at - 1 : at);
    }

    /// True when the step from route index \a from to \a to is a hop (`ROUTE_HOP_YD`).
    inline bool RouteHop(std::vector<Point> const& route, std::size_t from, std::size_t to, float hopYd = ROUTE_HOP_YD)
    {
        if (from >= route.size() || to >= route.size() || from == to)
            return false;
        return Dist(route[from], route[to][0], route[to][1], route[to][2]) > hopYd;
    }

    /// The next waypoint of a run-back from route index \a at toward route index \a goal, the member at (x, y, z). The
    /// member walks the route leg by leg rather than one straight line: the waypoint moves on to the furthest point toward
    /// the goal, up to the next hop, that the member stands within twice \a arriveYd of (its own path passes a point a few
    /// yards off the leader's line, and where the leader's walk came back past the same spot - a detour to an object, a
    /// pack pulled back - the loop between is cut), then one point toward the goal while the member stands within
    /// \a arriveYd of it. A member standing across a hop ahead (within `ROUTE_HOP_YD` of its far side, nearer it than the
    /// near side) moves the waypoint across. Returns \a goal once it is reached.
    inline std::size_t RunBackNext(std::vector<Point> const& route, std::size_t at, std::size_t goal, float x, float y, float z,
        float arriveYd)
    {
        if (route.empty())
            return goal;
        if (at >= route.size())
            at = route.size() - 1;
        if (goal >= route.size())
            goal = route.size() - 1;
        std::size_t probe = at;
        while (probe != goal)
        {
            std::size_t const next = RouteStep(probe, goal);
            if (RouteHop(route, probe, next))
            {
                // A member already across the hop (it took the link on its own, a follow's crossing) stands within a hop's
                // reach of the far side and nearer it than the near side: the waypoint moves across with it.
                float const farYd = Dist(route[next], x, y, z);
                if (farYd > ROUTE_HOP_YD || farYd >= Dist(route[probe], x, y, z))
                    break;
                at = next;
            }
            probe = next;
            if (Dist(route[probe], x, y, z) <= arriveYd * 2.0f)
                at = probe;
        }
        while (at != goal && Dist(route[at], x, y, z) <= arriveYd)
            at = RouteStep(at, goal);
        return at;
    }

    /// The route point a run-back walks to from waypoint \a at: up to \a lookahead points on toward \a goal, stopping
    /// before a hop (the member walks to the hop's near side and takes the link there).
    inline std::size_t RunBackAhead(std::vector<Point> const& route, std::size_t at, std::size_t goal, std::size_t lookahead)
    {
        std::size_t ahead = at;
        for (std::size_t n = 0; n < lookahead && ahead != goal; ++n)
        {
            std::size_t const next = RouteStep(ahead, goal);
            if (RouteHop(route, ahead, next))
                break;
            ahead = next;
        }
        return ahead;
    }

    /// When waypoint \a at is the far side of a hop the member has not crossed yet: the hop's near-side route point (the
    /// neighbour of \a at across the hop that the member stands nearer than \a at), else route.size().
    inline std::size_t PendingHopFrom(std::vector<Point> const& route, std::size_t at, float x, float y, float z)
    {
        if (at >= route.size())
            return route.size();
        float const atYd = Dist(route[at], x, y, z);
        for (std::size_t n : { at - 1, at + 1 })
        {
            if (n >= route.size())
                continue;
            if (RouteHop(route, n, at) && Dist(route[n], x, y, z) < atYd)
                return n;
        }
        return route.size();
    }

    /// A nav link's two mouths and its radius.
    struct LinkEnds
    {
        Point A;
        Point B;
        float Radius = 0.0f;
        bool Bidirectional = false;
    };

    /// Whether one of \a links joins \a near to \a far: a mouth within its radius and a hop's reach of each. A hop of the
    /// route that no link joins is a gap in the record (the leader charged or leapt): it is walked.
    inline bool LinkJoins(std::vector<LinkEnds> const& links, Point const& near, Point const& far, float slackYd = ROUTE_HOP_YD)
    {
        auto const at = [slackYd](Point const& p, Point const& mouth, float radius) { return Dist(p, mouth[0], mouth[1], mouth[2]) <= radius + slackYd; };
        for (LinkEnds const& link : links)
            if ((at(near, link.A, link.Radius) && at(far, link.B, link.Radius))
                || (link.Bidirectional && at(near, link.B, link.Radius) && at(far, link.A, link.Radius)))
                return true;
        return false;
    }

    /// The walked yards of the route between two of its points, a hop counting \a hopYd.
    inline float RouteYards(std::vector<Point> const& route, std::size_t from, std::size_t to, float hopYd)
    {
        if (from >= route.size() || to >= route.size())
            return -1.0f;
        float yards = 0.0f;
        while (from != to)
        {
            std::size_t const next = RouteStep(from, to);
            yards += RouteHop(route, from, next) ? hopYd : Dist(route[from], route[next][0], route[next][1], route[next][2]);
            from = next;
        }
        return yards;
    }

    /// A spot the regroup keeps clear of: the creature's reach round it, on its own floor.
    struct Danger
    {
        Point At;
        float ReachYd = 0.0f;
    };

    /// Whether the route from \a from to \a to leads through the reach of one of \a standing on its own floor. A hop is no walk: only its ends count.
    inline bool RouteShut(std::vector<Point> const& route, std::size_t from, std::size_t to, std::vector<Danger> const& standing, float floorYd)
    {
        if (from >= route.size() || to >= route.size())
            return false;
        for (std::size_t i = from;; i = RouteStep(i, to))
        {
            for (Danger const& danger : standing)
                if (std::fabs(route[i][2] - danger.At[2]) <= floorYd && std::hypot(route[i][0] - danger.At[0], route[i][1] - danger.At[1]) < danger.ReachYd)
                    return true;
            if (i == to)
                return false;
        }
    }

    /// The regroup point after a wipe: the last route point toward \a goal that the walk from \a from (where the released
    /// members stand up) reaches without entering a danger; \a from itself when the next point is in one. \a blocker is the
    /// index of the danger that stopped it, or dangers.size(). Dangers on the way before \a from do not count: nobody
    /// walks there.
    inline std::size_t ClearGoal(std::vector<Point> const& route, std::size_t from, std::size_t goal, std::vector<Danger> const& dangers,
        float floorYd, std::size_t& blocker)
    {
        blocker = dangers.size();
        if (route.empty())
            return 0;
        from = std::min(from, route.size() - 1);
        goal = std::min(goal, route.size() - 1);
        auto const blockedBy = [&](std::size_t i)
        {
            for (std::size_t n = 0; n < dangers.size(); ++n)
            {
                float const dx = route[i][0] - dangers[n].At[0];
                float const dy = route[i][1] - dangers[n].At[1];
                if (std::fabs(route[i][2] - dangers[n].At[2]) <= floorYd && dx * dx + dy * dy <= dangers[n].ReachYd * dangers[n].ReachYd)
                    return n;
            }
            return dangers.size();
        };
        std::size_t at = from;
        blocker = blockedBy(at);
        while (blocker == dangers.size() && at != goal)
        {
            std::size_t const next = RouteStep(at, goal);
            blocker = blockedBy(next);
            if (blocker == dangers.size())
                at = next;
        }
        return at;
    }

    /// The route index a regroup after a wipe stands at: \a backYd of walked route from \a wipeIndex (the point nearest the
    /// wiped pull) back toward \a from (where the released members stand up), so the party re-forms out of the pack's reach,
    /// not on top of it.
    inline std::size_t SafeIndexBefore(std::vector<Point> const& route, std::size_t wipeIndex, float backYd, std::size_t from = 0)
    {
        if (route.empty())
            return 0;
        std::size_t i = std::min(wipeIndex, route.size() - 1);
        from = std::min(from, route.size() - 1);
        float walked = 0.0f;
        while (i != from && walked < backYd)
        {
            std::size_t const next = RouteStep(i, from);
            walked += Dist(route[i], route[next][0], route[next][1], route[next][2]);
            i = next;
        }
        return i;
    }

    /// What one member still lacks before the party resumes after a regroup.
    struct MemberReady
    {
        bool Alive = false;
        float DistanceYd = 0.0f;        // from the regroup point
        float HealthPct = 100.0f;
        float ManaPct = 100.0f;         // 100 for a member without mana
        bool Healer = false;
        uint32 BuffsMissing = 0;        // party buffs a member of the party could cast
        bool InCombat = false;
    };

    /// Whether a party's healer (\a healer) out of combat heals before it raises the dead or sits to drink: a living member in its reach has
    /// \a lowestPct of its health, which periodic damage goes on taking after a fight, and the healer has the mana for its heals.
    constexpr float HEAL_FIRST_PCT = 50.0f;
    constexpr float HEAL_FIRST_MANA_PCT = 10.0f;
    constexpr bool HealsFirst(bool healer, float manaPct, float lowestPct)
    {
        return healer && manaPct >= HEAL_FIRST_MANA_PCT && lowestPct < HEAL_FIRST_PCT;
    }

    struct ResumeConfig
    {
        float RegroupYd = 12.0f;        // a member stands this near the regroup point
        float HealthPct = 90.0f;        // every member's health
        float HealerManaPct = 80.0f;    // a healer's mana
        uint32 TopUpMs = 25000;         // the rebuff and top-up wait after the last member arrived is bounded by this
    };

    enum class Resume : uint8 { Wait, Gather, TopUp, Go };
    inline char const* ResumeName(Resume resume)
    {
        switch (resume)
        {
            case Resume::Wait:   return "wait";
            case Resume::Gather: return "gather";
            case Resume::TopUp:  return "top_up";
            case Resume::Go:     return "go";
        }
        return "?";
    }

    /// Whether the party resumes: every member alive and at the regroup point (`Gather` while one is not), then rebuffed,
    /// healed and the healers' mana up (`TopUp` while one is not, for at most `TopUpMs` after the last arrival), then `Go`.
    /// A fight in the meantime is `Wait`: the party fights it first.
    inline Resume ResumeState(std::vector<MemberReady> const& members, uint32 gatheredMs, ResumeConfig const& config = {})
    {
        bool gathered = true;
        bool topped = true;
        for (MemberReady const& m : members)
        {
            if (m.InCombat)
                return Resume::Wait;
            if (!m.Alive || m.DistanceYd > config.RegroupYd)
                gathered = false;
            else if (m.HealthPct < config.HealthPct || (m.Healer && m.ManaPct < config.HealerManaPct) || m.BuffsMissing)
                topped = false;
        }
        if (!gathered)
            return Resume::Gather;
        if (!topped && gatheredMs < config.TopUpMs)
            return Resume::TopUp;
        return Resume::Go;
    }

    /// Whether a party whose fight goes on is whole again: nobody is dead, every member stands within FIGHT_BACK_YD of the tank (none is
    /// on its way back from a release) and has FIGHT_BACK_HEALTH_PCT of its health. The recovery of a death then ends in the fight, and the
    /// run plans on as in any fight; a wipe's recovery regroups first: the pack that wiped the party may hold it in combat from afar, and the
    /// party would walk back into all of it. \a members: `DistanceYd` is from the tank.
    constexpr float FIGHT_BACK_YD = 45.0f;
    constexpr float FIGHT_BACK_HEALTH_PCT = 60.0f;
    inline bool WholeInFight(bool wipe, bool partyInCombat, std::vector<MemberReady> const& members)
    {
        return !wipe && partyInCombat && !members.empty() && std::all_of(members.begin(), members.end(), [](MemberReady const& m)
            { return m.Alive && m.DistanceYd <= FIGHT_BACK_YD && m.HealthPct >= FIGHT_BACK_HEALTH_PCT; });
    }

    /// Whether the pull the party was committed to is let go as it resumes: it was fought (\a fought) and what lives of it went home.
    /// The route's next pull is picked then, and its way planned. A pull nobody fought yet stays, and so does one all dead (its
    /// end is still to be noted) or still fighting.
    constexpr bool LetsPullGo(bool fought, uint32 living, uint32 fighting)
    {
        return fought && living && !fighting;
    }
}

#endif // TRINITYCORE_BOT_RECOVERY_RULES_H
