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
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <vector>

/// The death and wipe recovery decisions of a dungeon run (`BotRecoveryOrders`), on plain values so they are tested
/// offline: a dead member's release or wait, the cleared route the party walked, the run-back along it, the regroup
/// point and the resume test.
namespace BotRecoveryRules
{
    /// What a dead member does: wait for a battle resurrection (an encounter is in progress and a living member holds
    /// one ready with a charge left), wait for a resurrection after the fight (a living carrier of a resurrection is in
    /// reach), wait as a corpse for the boss encounter to end (a kill, or the boss's reset once nobody on the map is left
    /// alive), or release to the instance's entrance and run back.
    enum class DeathCall : uint8 { WaitBattleRes, WaitRes, Release, WaitEncounterEnd };
    inline char const* DeathCallName(DeathCall call)
    {
        switch (call)
        {
            case DeathCall::WaitBattleRes:    return "wait_battle_res";
            case DeathCall::WaitRes:          return "wait_res";
            case DeathCall::Release:          return "release";
            case DeathCall::WaitEncounterEnd: return "wait_encounter_end";
        }
        return "?";
    }

    struct DeathView
    {
        bool Wipe = false;              // the run's wipe latch is on (enough of the party is dead)
        bool AllDead = false;           // no living member of the party is on the map
        bool Encounter = false;         // a boss encounter of the instance is in progress
        bool Keystone = false;          // a keystone run's shared battle resurrection charges apply (the whole dungeon)
        bool TankOrHealer = false;      // the dead member is the run's tank or a healer
        uint32 Charges = 0;             // the instance's battle resurrection charges
        bool BattleResReady = false;    // a living member carries a battle resurrection off cooldown
        bool Carrier = false;           // a living member in reach carries a resurrection
        bool PartyInCombat = false;     // a living member is in combat
        uint32 DeadMs = 0;              // how long the member has been dead
        uint32 OutOfCombatMs = 0;       // how long the living party has been out of combat (0 while in combat)
    };

    struct DeathConfig
    {
        uint32 ResWaitMs = 90000;       // a carrier's wait is bounded by this from the death
        uint32 ResAfterCombatMs = 20000; // and by this from the end of the fight (the carrier raises out of combat)
        uint32 EncounterHoldMs = 180000; // a corpse waits for a boss encounter's end at most this long from the death
    };

    /// The dead member's call. In a boss encounter the corpse stays a corpse until the encounter ends: a dungeon boss's
    /// combat pulse engages every living player on the map, so a member released to the entrance is in the fight again
    /// the moment it stands up there, holds the boss in combat after the rest of the party died, and runs back alone into
    /// it. Before a wipe a ready battle resurrection with a charge is waited for instead. Once the last living member
    /// dies (or disengages) the boss resets, the encounter ends and the corpses release together; a corpse dead longer
    /// than `EncounterHoldMs` in an encounter releases (a carrier's resurrection after the fight is still waited for).
    /// Out of an encounter a wipe (the latch, or nobody left standing) releases everyone together, and a carrier is waited
    /// for up to `ResWaitMs` from the death and `ResAfterCombatMs` past the fight's end. In a keystone run a tank or healer
    /// that dies in a trash fight waits for the battle resurrection while a charge and a ready one are there (the
    /// dungeon's shared charges are spent on the roles a pull cannot finish without).
    inline DeathCall DecideDeath(DeathView const& view, DeathConfig const& config = {})
    {
        if (view.Encounter)
        {
            if (!view.Wipe && !view.AllDead && view.BattleResReady && view.Charges > 0)
                return DeathCall::WaitBattleRes;
            if (view.DeadMs < config.EncounterHoldMs)
                return DeathCall::WaitEncounterEnd;
            return view.Carrier && !view.Wipe && !view.AllDead ? DeathCall::WaitRes : DeathCall::Release;
        }
        if (view.Wipe || view.AllDead)
            return DeathCall::Release;
        if (view.Keystone && view.TankOrHealer && view.PartyInCombat && view.BattleResReady && view.Charges > 0)
            return DeathCall::WaitBattleRes;
        if (!view.Carrier)
            return DeathCall::Release;
        if (view.DeadMs >= config.ResWaitMs)
            return DeathCall::Release;
        if (!view.PartyInCombat && view.OutOfCombatMs >= config.ResAfterCombatMs)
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

    /// The route index a regroup after a wipe stands at: \a backYd of walked route before \a wipeIndex (the point
    /// nearest the wiped pull), so the party re-forms out of the pack's reach, not on top of it.
    inline std::size_t SafeIndexBefore(std::vector<Point> const& route, std::size_t wipeIndex, float backYd)
    {
        if (route.empty())
            return 0;
        if (wipeIndex >= route.size())
            wipeIndex = route.size() - 1;
        float walked = 0.0f;
        std::size_t i = wipeIndex;
        while (i > 0 && walked < backYd)
        {
            float const dx = route[i][0] - route[i - 1][0];
            float const dy = route[i][1] - route[i - 1][1];
            float const dz = route[i][2] - route[i - 1][2];
            walked += std::sqrt(dx * dx + dy * dy + dz * dz);
            --i;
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
}

#endif // TRINITYCORE_BOT_RECOVERY_RULES_H
