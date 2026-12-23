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
#ifndef TRINITYCORE_BOT_CHARGE_PLAN_H
#define TRINITYCORE_BOT_CHARGE_PLAN_H

#include "BotHazardMgr.h"
#include "ObjectGuid.h"
#include <vector>

/// Who of a party takes which of the creatures that run at a target (a `bot_hazard_creature_charge` row), and where every
/// member stands meanwhile. Each creature stops on the first player it comes within reach of and hits it, so all the paths,
/// which converge on the target, are shared by where the members stand:
///
/// - The `First` member (the tank) stands beside the target, where every path ends: it stops whatever nobody else has
///   stopped. It takes them one after another for as long as its health bears them.
/// - Each member that `Relieves` it takes one ahead of it while the hit leaves that member `RELIEF_KEEPS` of its health.
/// - A creature it should not take is taken farther out on its path by the member that bears the hit best.
/// - A creature whose path crosses a taker's spot while the taker is there hits it too: it counts as the taker's.
/// - The others stand where no path passes them before its own taker.
/// - Who takes which one, and who waits, stays as the plan before had it until another choice is better by a margin.
///
/// Pure geometry and arithmetic: `BotAI::UpdateChargeBlock` builds the inputs and carries the orders out.
namespace BotChargePlan
{
    struct Runner
    {
        ObjectGuid Guid;
        BotHazard::CreatureChargeRow const* Row = nullptr;
        float X = 0.0f;
        float Y = 0.0f;
        float TargetX = 0.0f;
        float TargetY = 0.0f;
        float Speed = 0.0f;             // yd/s
        float Reach = 0.0f;             // the runner's and a player's combat reach, added to InterceptRange
        bool Running = true;            // false: still, it runs no sooner than StartsInSec
        float StartsInSec = 0.0f;
        ObjectGuid Taker;               // who takes it by the plan before this one
    };

    struct Member
    {
        ObjectGuid Guid;
        float X = 0.0f;
        float Y = 0.0f;
        float Speed = 0.0f;             // yd/s
        bool First = false;             // the tank
        bool Relieves = false;          // a damage dealer: it takes one off the First member while it is healthy
        bool Free = true;               // false: it cannot leave what it holds yet and gets no order; its share is still counted
        float Health = 1.0f;            // of its maximum
        float HitLoss = 0.0f;           // what one hit takes from it, of its maximum health
        float SinceHitSec = 1000.0f;    // since its last hit by such a creature
        bool HasSpot = false;           // where the plan before this one had it stand: kept while it is as good as another
        float SpotX = 0.0f;
        float SpotY = 0.0f;
        bool Waits = false;             // the plan before this one had it wait for a creature
        bool HasAnchor = false;         // the healer: its spot stays within AnchorYd of the anchor (the tank)
        float AnchorX = 0.0f;
        float AnchorY = 0.0f;
        float AnchorYd = 0.0f;
        bool HasArena = false;          // a boss encounter's arena: its spot stays inside it, or on the target's own floor
        float ArenaX = 0.0f;
        float ArenaY = 0.0f;
        float ArenaYd = 0.0f;
        bool HasFoe = false;            // what it attacks: a spot within FoeYd of it comes before one outside
        float FoeX = 0.0f;
        float FoeY = 0.0f;
        float FoeYd = 0.0f;
    };

    enum class Duty : uint8
    {
        Take,       // on the path of a creature that runs
        Wait,       // where it takes the next one
        Clear       // out of the paths the others take
    };

    /// One creature's taker, in the order they arrive.
    struct Share
    {
        ObjectGuid Member;
        ObjectGuid Runner;
        uint32 RunnerIndex = 0;
        float InSec = 0.0f;             // until it hits
        float HealthAfter = 0.0f;       // the member's health after it and those before it, of its maximum
    };

    struct Order
    {
        ObjectGuid Member;
        Duty What = Duty::Clear;
        ObjectGuid Runner;              // Take, Wait: the next one it takes
        uint32 RunnerIndex = 0;
        float X = 0.0f;
        float Y = 0.0f;
        float WalkSec = 0.0f;
        float RunnerSec = 0.0f;         // until the runner is within reach of the spot
        float TargetYd = 0.0f;          // the spot's distance to the target
        bool Late = false;              // the runner passes the spot before the member is there
        bool InWay = false;             // it stands in the way of a running creature another member takes
        uint32 Shares = 0;              // how many it takes in all
    };

    struct Plan
    {
        std::vector<Share> Shares;
        std::vector<Order> Orders;      // one for each free member
    };

    /// The First member takes a creature while this much of its health is left after the hit.
    constexpr float FIRST_KEEPS = 0.35f;
    /// A member that `Relieves` takes one the First member would bear with this much of its own health left after the hit, and no
    /// second one within `RELIEF_GAP_SEC`: the first is healed before. One it is on its way to stays its own at `CHANGE_TAKER` less.
    constexpr float RELIEF_KEEPS = 0.6f;
    constexpr float RELIEF_GAP_SEC = 5.0f;
    /// Another member takes one only with this much left, while someone else can.
    constexpr float OTHER_KEEPS = 0.08f;
    /// A creature changes its taker only for one that keeps this much more of its health; it goes back to the First member only when that
    /// one keeps this much and one more hit above `FIRST_KEEPS`: its health moves by a hit between two plans.
    constexpr float CHANGE_TAKER = 0.1f;

    /// \a keepOut: the shapes no spot lies in (the still creatures' reach).
    Plan PlanCharges(std::vector<Runner> const& runners, std::vector<Member> const& members, std::vector<BotHazard::EscapeShape> const& keepOut);

    /// Yards from \a runner to where it first has (\a x, \a y) within its reach less \a marginYd, along its path; -1 when it
    /// stops at the target before that.
    float ReachedAfterYd(Runner const& runner, float x, float y, float marginYd);
}

#endif
