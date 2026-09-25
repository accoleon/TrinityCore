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
#include "ObjectGuid.h"
#include "Position.h"
#include <string>
#include <unordered_map>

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
    NoFlightMaster,     // taxi: no flight-master node near the bot
    NoTaxiRoute,        // taxi: no taxi route from there to a node near the destination
    MissingMoney,       // taxi: the bot cannot pay the fare
    MissingMount,       // mount: the mount spell's data is not loaded
};

/// Which candidate mode the caller should execute. The controller only has to
/// branch on this: the walk is what it already does, the hearth and the taxi
/// need an action (`BotTravelMgr` performs the taxi plan with the controller's
/// own movement helpers).
enum class BotTravelMode : uint8
{
    None = 0,   // no usable mode: the destination is not reachable with what the bot has
    Walk,       // the movement generators do it; the caller just walks
    Mount,      // summon the bot's mount and walk there faster
    Taxi,       // walk to the flight master, then fly
    Hearth,     // cast the hearthstone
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
    BotTravelModeEstimate Taxi;

    /// False when the caller must not walk to the destination (the guide marks
    /// the hop `|noway`: a flight path, a portal or a boat covers it). The walk
    /// is still *priced* - it is the comparison the other modes are logged
    /// against - but `PickTravelMode` will not choose it.
    bool WalkAllowed = true;

    /// Taxi plan, only meaningful while `Taxi.IsReady()`: the node the bot walks
    /// to (the flight master) and the node it flies to.
    uint32 TaxiSourceNode = 0;
    uint32 TaxiDestNode = 0;
    /// Number of taxi hops the price covers (1 = a direct flight).
    uint32 TaxiHops = 0;

    /// Path length the walk and mount prices were derived from, in yards.
    float PathLength = 0.0f;
    /// True when the mmaps path could not be used and the great-circle distance
    /// was priced instead (also recorded in the mode notes).
    bool Approximate = false;

    /// One compact line, e.g. `travel estimate to (-9375, -2303) map 0:
    /// walk 42 s, mount n/a (needs level 10, Apprentice Riding), hearth
    /// n/a (on cooldown 30 s), taxi 31 s (node 2 -> 582, 1 hop)`.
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
/// The prices come from the core's own data - the bot's `Player::GetSpeed`, the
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

    ///
    /// \a walkAllowed = false marks a hop the guide says cannot be walked
    /// (`|noway`): the walk is still priced for comparison, but
    /// `PickTravelMode` will not choose it.
    BotTravelEstimate EstimateTravelTime(Player* bot, WorldLocation const& dest, bool walkAllowed = true) const;

    /// Which mode the caller should use for \a estimate: the cheapest ready
    /// mode that beats the walk by its own margin, or `Walk` when walking is
    /// what the bot would do anyway, or `None` when nothing usable is left (a
    BotTravelMode PickTravelMode(BotTravelEstimate const& estimate) const;

    /// The `Bot.Travel.Taxi` gate (the taxi executor).
    bool TaxiEnabled() const;

    /// World position of a taxi node, on the node's own map.
    static bool GetTaxiNodePosition(uint32 nodeId, WorldLocation& pos);

    /// How close the bot has to be to the flight master's node to board (yd).
    static float TaxiBoardRange();

    /// Board the flight from \a sourceNode to \a destNode: resolve the core's own
    /// taxi route for the bot, record the nodes it flies (the bot's taximask,
    /// which is what the flight master's menu would have taught it) and start
    /// the flight. Returns false - with \a summary as the reason - when there is
    /// no route, the bot cannot pay, or the core refused the flight.
    bool BoardTaxi(Player* bot, uint32 sourceNode, uint32 destNode, std::string& summary);

    /// Give the bot the riding and the ground mount a level-10 character has in
    /// retail (the client teaches Apprentice Riding at 10, and every account owns
    /// a ground mount). Bots have no trainer and no mount journal, so the
    /// framework grants both - the same "the bot has what the client would have
    /// given it" model as the granted off-hand flags (patch 0054). Idempotent and
    /// cheap; called from the bot AI tick.
    void EnsureMountAbility(Player* bot);

    /// Summon the bot's mount if it is not already riding. Only the mount spell
    /// is cast - the speed comes from the mount's capability aura, so nothing is
    /// faked. Returns true (with \a summary) when the bot is riding afterwards.
    bool TryStartMount(Player* bot, BotTravelEstimate const& estimate, std::string& summary);

    /// Forget a bot's travel bookkeeping (logout).
    void StopBot(ObjectGuid guid);

    /// The `Bot.Travel.Estimates` gate for the guide hook.
    bool EstimatesEnabled() const;

    /// The `Bot.Travel.Enabled` gate for the executor.
    bool TravelEnabled() const;

    /// Start the hearthstone for \a estimate's destination.
    ///
    /// The walk is what the movement generators do anyway and the mount is not
    /// executable yet (bots own no mount - see the class comment), so the
    /// hearthstone is the only mode this entry point starts; the taxi is a
    /// *plan* (walk to the flight master, then fly) and is driven by the caller
    /// with `BoardTaxi` + its own movement helpers, after `PickTravelMode`
    /// selected it. The hearthstone is cast only when it beats the best mode that
    /// needs no action by `HEARTH_EXECUTE_SAVING_SECONDS`, so a marginal saving
    /// does not spend a 30 minute cooldown.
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
    /// spell is there and `HEARTH_CAST_SECONDS` otherwise.
    float _hearthCastSeconds = 10.0f;

    /// The mount entry whose capability set \a bot passes right now, as a summon
    /// spell id (`0` = none found yet). The exact lookup the summoning aura
    /// performs, so a mount the bot or the area cannot satisfy is never chosen.
    uint32 FindRidableMountSpell(Player* bot) const;

    /// Per-bot mount bookkeeping: the summon spell the bot can use here (`0` = no
    /// mount resolvable in this area yet) and when the next check may run. Mutable
    /// because the estimator reports the mount mode's availability from it while
    /// the AI tick fills it (`EnsureMountAbility`).
    mutable std::unordered_map<ObjectGuid, uint32> _mountSpellByBot;
    std::unordered_map<ObjectGuid, uint32> _nextMountCheckMs;

    bool _loaded = false;
};

#define sBotTravelMgr BotTravelMgr::instance()

#endif // TRINITYCORE_BOT_TRAVEL_MGR_H
