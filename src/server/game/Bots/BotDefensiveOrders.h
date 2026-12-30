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

#ifndef TRINITYCORE_BOT_DEFENSIVE_ORDERS_H
#define TRINITYCORE_BOT_DEFENSIVE_ORDERS_H

#include "BotDefensiveValue.h"
#include "BotGatherProjection.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <map>
#include <optional>
#include <utility>
#include <vector>

class BotInstanceController;
class Player;
class SpellInfo;
namespace BotDefensivePlan { struct Member; }

/// The world's side of `BotDefensiveValue`: what the timeline expects at each member of a party, which of its own defensives the value rule
/// decides on, and the one it presses now. The controller plans it with the defensive orders; the guard plan's own steps and the rotation's
/// rows press such a defensive only when the rule chose it or the member dies without one.
namespace BotDefensiveOrders
{
    struct MemberState
    {
        BotDefensiveValue::Track Track;
        uint32 SampledMs = 0;
        uint32 PlannedMs = 0;           // the last plan
        std::vector<uint32> Decides;    // bot-state: owner MemberState - the defensives the rule decides on
        uint32 Spell = 0;               // the one to press now (0: none)
        uint32 SinceMs = 0;
        bool Open = false;              // the member is in danger: none is held
        std::vector<std::pair<uint32, float>> Losses;   // bot-state: owner MemberState - when and how much health it lost, percent, over `LOST_MS`
        float HealthPct = -1.0f;        // at the last plan (negative: none)
        std::vector<uint32> GuardKept;  // bot-state: owner MemberState - kept back while the member lives without them: the long ones the guard plan needs later, those that bar its strikes on a creature killed first
        std::vector<uint32> PlanKept;   // bot-state: owner MemberState - of `GuardKept` those of a member other than the tank that the guard plan needs later: they answer no projected hit either
        std::vector<uint32> Held;       // bot-state: owner MemberState - the ready ones kept back, as last reported
        uint32 HeldMs = 0;
        uint8 Verdict = 0;
        uint32 ForecastMs = 0;          // the last report of what is expected
        uint32 KeptButton = 0;          // the member's defensive that returns its health (`BotDefensiveAura::HealthReturn`; 0: none)
        uint32 KeptCast = 0;            // ... what it casts of it now: the button, or the spell that gives the health back (0: nothing)
        uint32 KeptLandMs = 0;          // ... the landing of the blow it goes up for (0: it takes the health back)
        float KeptPct = -1.0f;          // the health its standing aura gives back (negative: none stands)
        std::optional<Position> KeptAt;  // ... and the place
        uint32 KeptWaitMs = 0;          // the last report that the health is not taken back yet
        std::vector<BotDefensiveValue::Second> Gather;  // bot-state: owner MemberState - a tank's gather ahead,
        uint32 GatherMs = 0;                            // ... and when it was projected
        std::vector<BotGatherProjection::TankSecond> GatherSeconds;     // bot-state: owner MemberState - the same in health, with every member's part,
        std::vector<ObjectGuid> GatherBodies;                           // bot-state: owner MemberState - ... and whose the parts are
        std::pair<ObjectGuid, uint32> External;         // the member and its spell the plan of the gather puts on the tank now (0: none)
        BotDefensiveValue::Outlook Near;    // what the last plan expects at the member (nothing: no fight)
        /// How long one of its long defensives took from its press until it was ready again: talents give time back as the fight goes.
        struct Recovery { uint32 PressedMs = 0; uint32 SeenMs = 0; };
        std::map<uint32, Recovery> Recoveries;  // bot-state: owner MemberState - by spell
        std::map<ObjectGuid, uint32> Circles;   // bot-state: owner MemberState - by bearer or burning creature, the latest landing reported
    };

    /// What the route of one party holds ahead.
    struct PartyState
    {
        uint32 AheadMs = 0;                                     // when `Ahead` was read
        BotDefensiveValue::Ahead Ahead;                         // `NextMs`, from `AheadMs` on
    };

    struct State
    {
        std::map<ObjectGuid, MemberState> Members;      // bot-state: owner State
        std::map<ObjectGuid, PartyState> Parties;       // bot-state: owner State - by group
    };

    /// Plans \a player of a party of five at \a nowMs: its choice becomes a hit of \a member with that defensive planned, and each of
    /// \a member's defensives gets its worth.
    void PlanMember(BotInstanceController& controller, Player* player, BotDefensivePlan::Member& member, float fightLeftSec, uint32 nowMs);

    /// The least health \a caster is left with, % of its maximum, while its redirect \a info hands it its share of what the gather of \a tank still deals the
    /// tank, for as long as the redirect stands (`BotGatherProjection::RedirectLeavesPct`); none without a gather of \a tank's.
    std::optional<float> RedirectLeavesPct(Player* caster, Player const* tank, SpellInfo const* info);

    /// The member and its external that the plan of \a tank's gather puts on it now (0: none). Requires the controller's lock.
    std::pair<ObjectGuid, uint32> ExternalFor(BotInstanceController& controller, Player const* tank);

    /// Whether the value rule decides when \a bot presses its own \a spell, and whether it keeps it for now. Called with the instance's controller
    /// held or not.
    bool Decides(Player const* bot, uint32 spell);
    bool Holds(Player const* bot, uint32 spell);
    /// Whether \a bot's own \a spell is kept for a later step of the guard plan, from the hits projected to kill it too.
    bool KeptForPlan(Player const* bot, uint32 spell);

    /// What \a bot's own \a spell takes off all that the last plan expects at it while it stands, % of its maximum health (0: not known).
    float WorthOf(Player* bot, uint32 spell);

    /// ... and as the last answer of a dying \a bot, at the rate it loses health now: an immunity and a cooldown that is pressed for its attack
    /// count with what they take off too.
    float LastWorthOf(Player* bot, uint32 spell);

    /// Whether \a spell makes \a bot immune to the schools of most of what the last plan expects at it (Cloak of Shadows under magic ticks).
    bool StopsAhead(Player* bot, uint32 spell);

    /// Whether \a bot stands in its own \a stance now by what the last plan expects at it (`BotDefensiveValue::WearsStance`); false without a plan.
    bool WearsStance(Player* bot, uint32 stance);


    /// The damage the last plan of \a bot's party of five expects at it within \a lengthMs, percent of its maximum health (0: no such plan).
    float AheadPctOf(Player const* bot, uint32 lengthMs);

    /// The health \a player lost over the last `BotDefensiveValue::LOST_MS` to what still strikes it, percent, by the last plan of its party of five (0: no such plan).
    float LostPctOf(Player const* player);

    /// What is known to land on \a bot within `BotDefensiveValue::BLOW_MS` beside the strikes of a creature that burns its party, % of its maximum
    /// health.
    float NearLossPct(Player const* bot);


    /// The cast of its health-returning defensive \a bot is ordered to make now: the spell (0: none) and the landing of the blow it answers (0: it
    /// takes the health back). `NoteKept`: it was cast.
    std::pair<uint32, uint32> KeptCastOf(Player const* bot);
    void NoteKept(Player const* bot);
    /// The place its standing aura takes \a bot back to (none: not known).
    std::optional<Position> KeptPlaceOf(Player const* bot);
}

#endif // TRINITYCORE_BOT_DEFENSIVE_ORDERS_H
