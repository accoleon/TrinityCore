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

#ifndef TRINITYCORE_BOT_PATROL_ORDERS_H
#define TRINITYCORE_BOT_PATROL_ORDERS_H

#include "BotDungeonMgr.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <array>
#include <functional>
#include <map>
#include <vector>

class Creature;
class Player;

/// A waypoint patrol whose path comes within its aggro reach of a fight's point: `ReturnMs` the estimated walk until it is in
/// reach (0 when in reach now), `PathYd` its distance from the point.
struct PatrolJoin
{
    Creature* Patrol = nullptr;
    uint32 ReturnMs = 0;
    float PathYd = 0.0f;
};

/// The patrol lane of the instance controller: waypoint patrols (alive, hostile, not fighting, aggressive, on a path) whose
/// walk reaches a fight. Three readers use it:
///   * the hold spot's draw test (`DrawPatrols`, `DrawCrossedBy`): a spot whose line from the pack's head crosses a patrol's
///     path within its aggro reach is refused (`BotDungeonMgr::PickHoldSpot`);
///   * the gather capacity lane (`Joiners`): a patrol that reaches the pack's centre before the projected kill joins the
///     candidate's projection;
///   * the members' stand (`StandSpot`): a fighting non-tank member standing where a patrol's walk reaches within the
///     horizon moves beside the tank (`Group.pull.patrol_stand`), called by the melee posture (`BotAI::UpdateCombatPosture`).
class TC_GAME_API BotPatrolOrders
{
public:
    /// The lane's state: per run (its group) and member, the spot off a patrol's path and until when it holds (getMSTime), and
    /// when the member's own point was last tested.
    struct Stand
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
        uint32 UntilMs = 0;
        uint32 TestedMs = 0;
    };
    struct State
    {
        std::map<ObjectGuid, std::map<ObjectGuid, Stand>> Stands;   // bot-state: owner State - group -> member -> its stand
    };

    /// The waypoint patrols within `BOT_DUNGEON_ROAM_SEARCH_YARDS` of the point whose path reaches it with \a extraYd more
    /// reach, \a skip (may be empty) false.
    static std::vector<PatrolJoin> Reaching(Player* bot, float x, float y, float z, float extraYd,
        std::function<bool(Creature const*)> const& skip);
    /// The patrols the hold spot's draw lines are tested against: those reaching the midpoint of \a bot and \a head, not in
    /// the run's pack.
    static std::vector<PatrolJoin> DrawPatrols(Player* bot, BotDungeonMgr::Run const& run, Creature* head);
    /// The patrol of \a patrols whose aggro reach the line from \a head to \a spot comes within; null when none.
    static Creature* DrawCrossedBy(Player* bot, Creature* head, std::vector<PatrolJoin> const& patrols,
        std::array<float, 3> const& spot);
    /// The patrols that join a fight at \a pack's centre before its projected end (\a fightSec; < 0: not killed, every one
    /// joins): their path reaches the centre with the party's spread and their walk until it is in reach is shorter. A creature
    /// of the pack, of the run's committed pack or of a route pull is no joiner (a route pull's patrol counts in its own pull).
    static std::vector<PatrolJoin> Joiners(Player* tank, BotDungeonMgr::Run const& run, std::vector<Creature*> const& pack,
        double fightSec);
    /// The spot of \a member, a fighting non-tank member of a run, while it stands where an un-engaged patrol's path comes
    /// within its aggro reach in the next horizon: a point beside the tank that the patrol's walk does not reach. False leaves
    /// the member's posture in charge.
    static bool StandSpot(Player* member, float& x, float& y, float& z);
};

#endif // TRINITYCORE_BOT_PATROL_ORDERS_H
