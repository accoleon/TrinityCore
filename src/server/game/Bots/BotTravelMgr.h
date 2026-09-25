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

#ifndef TRINITYCORE_BOT_TRAVEL_MGR_H
#define TRINITYCORE_BOT_TRAVEL_MGR_H

#include "Define.h"
#include "Position.h"
#include <string>

class Player;

/// Why a candidate travel mode can (not) be used for a destination. Doubles as
/// the stable part of the guide hook's log throttle: a change of state re-logs
/// the estimate, while the prices themselves (which shrink as the bot walks)
/// deliberately do not.
enum class BotTravelState : uint8
{
    Ready = 0,          // the mode could be started right now
    LevelTooLow,        // mount: below the riding level
    OnCooldown,         // hearth: the hearthstone spell is cooling down
    MissingItem,        // hearth: the bot does not carry a hearthstone
    DifferentMap,       // destination or homebind is on another map
    DestinationFar,     // hearth: the destination is not closer to the homebind
};

/// One priced candidate mode.
struct BotTravelModeEstimate
{
    BotTravelState State = BotTravelState::Ready;
    /// Travel time in seconds; only meaningful while the mode is `Ready`.
    float Seconds = 0.0f;
    /// Parenthetical detail for the log line ("" = nothing to add).
    std::string Note;

    bool IsReady() const { return State == BotTravelState::Ready; }
};

/// The candidate modes for one destination, priced in seconds.
struct BotTravelEstimate
{
    WorldLocation Destination;
    BotTravelModeEstimate Walk;
    BotTravelModeEstimate Mount;
    BotTravelModeEstimate Hearth;

    /// Path length the walk and mount prices were derived from, in yards.
    float PathLength = 0.0f;
    /// True when the mmaps path could not be used and the great-circle distance
    /// was priced instead (also recorded in the mode notes).
    bool Approximate = false;

    /// One compact line, e.g. `travel estimate to (-9375, -2303) map 0:
    /// walk 42 s, mount n/a (needs level 10, Apprentice Riding), hearth
    std::string Describe() const;

    /// Stable key for the log throttle: the destination plus each mode's
    /// availability (the guide hook prefixes the step index). The prices are not
    /// part of it, so a bot that keeps walking towards an unchanged destination
    /// with unchanged mode availability logs its estimate once.
    std::string ThrottleKey() const;
};

/// Travel time estimates for a bot heading to a destination (roadmap item 5,
/// first slice): price the candidate modes - walk, mount, hearthstone - in
/// seconds without executing any of them, so the estimates can be compared with
/// what actually happens before there is an executor.
///
/// This mirrors the LibRover model the guide uses on the client side (a Zygor
/// step only names *where* to go; LibRover's Dijkstra decides *how*): every mode
/// is a cost in seconds, a mode that cannot be used right now is dropped instead
/// of being chosen, and fixed penalties (a mount-up, Zygor's deliberately
/// uncompetitive hearthstone price) keep a mode from winning on raw distance
/// alone.
///
class TC_GAME_API BotTravelMgr
{
public:
    static BotTravelMgr* instance();

    BotTravelMgr(BotTravelMgr const&) = delete;
    BotTravelMgr(BotTravelMgr&&) = delete;
    BotTravelMgr& operator=(BotTravelMgr const&) = delete;
    BotTravelMgr& operator=(BotTravelMgr&&) = delete;

    void Load();

    bool IsLoaded() const { return _loaded; }


    /// The `Bot.Travel.Estimates` gate for the guide hook.
    bool EstimatesEnabled() const;

    /// The `Bot.Travel.Enabled` gate for the executor.
    bool TravelEnabled() const;

    ///
    ///
    /// Returns true when the cast was started, and fills \a summary with the
    /// one-line decision for the log (`hearth 75 s beats walk 1780 s (...)`) or
    /// an empty line when the mode is not worth it. A caller that gets true must
    /// forget its current move target: the bot is about to be teleported to its
    /// homebind, from where the destination is a different walk.
    bool TryStartTravel(Player* bot, BotTravelEstimate const& estimate, std::string& summary);

private:
    BotTravelMgr() = default;
    ~BotTravelMgr() = default;

    /// Length of the navmesh path from (\a srcX, \a srcY, \a srcZ) to \a dest, in
    /// yards, measured on the bot's map by the core's own `PathGenerator` (the
    /// same one the movement generators use). Falls back to the great-circle
    /// distance with `approximate` set when no navmesh path can be built (maps
    /// without mmaps, an unloaded tile, coordinates off the navmesh).
    float MeasurePathLength(Player* bot, float srcX, float srcY, float srcZ, WorldLocation const& dest,
        bool& approximate) const;

    /// Cast time of the hearthstone spell in seconds, from `SpellInfo` when the
    float _hearthCastSeconds = 10.0f;
    bool _loaded = false;
};

#define sBotTravelMgr BotTravelMgr::instance()

#endif // TRINITYCORE_BOT_TRAVEL_MGR_H
