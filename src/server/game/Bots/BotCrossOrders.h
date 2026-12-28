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

#ifndef TRINITYCORE_BOT_CROSS_ORDERS_H
#define TRINITYCORE_BOT_CROSS_ORDERS_H

#include "BotCrossRules.h"
#include "BotDungeonMgr.h"
#include "BotNavLinks.h"
#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <atomic>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

class BotInstanceController;
class InstanceMap;
class Player;

/// The nav-link crossing lane of the instance's order board: a member whose own walk does not reach where it is sent takes an
/// authored link (`BotNavLinks`) over the part the navmesh does not join. Its orders (`BotOrder::CrossFields`):
///   * Approach: the member walks to the near mouth of the link that ends nearer the target;
///   * Hop: from the near mouth it crosses to the far one - a straight spline, a ramp's walk, a drop, a swimmer's rise, or the
///     use of the link's object (Den of Nalorakk's Ethereal Pyres) and the wait for the server's script.
/// The lane decides on the member's own tick, where its movement code asks for a target (`TryCross` from a mouth, `TryApproach`
/// outside every mouth: the guide walk, the route, a gate, a boon, a pack, the follow, a chase, a run-back) or the stall probe
/// asks for it (`StallProbe`). An open hop owns the member's tick (`Execute`) until it is crossed, timed out, or dropped for a
/// hazard or a wipe. `Travel.navlink.*` rows.
///
/// The state is the controller's and is read and written with its lock held: a member's own ask runs on its instance map's
/// thread, a question about another member on the same map's thread, a logout on the world thread. `IsCrossing` and the drops
/// answer without a lock while no order of their step is open in any instance.
class TC_GAME_API BotCrossOrders
{
public:
    /// The id of a member's open order of one step, counted in \a live while it is set, however its record ends.
    class OpenOrder
    {
    public:
        explicit OpenOrder(std::atomic<std::size_t>& live) : _live(&live) { }
        ~OpenOrder() { Set(0); }
        OpenOrder(OpenOrder&& other) noexcept : _live(other._live), _id(other._id) { other._id = 0; }
        OpenOrder& operator=(OpenOrder&& other) noexcept
        {
            if (this != &other)
            {
                Set(0);
                _live = other._live;
                _id = other._id;
                other._id = 0;
            }
            return *this;
        }
        OpenOrder(OpenOrder const&) = delete;
        OpenOrder& operator=(OpenOrder const&) = delete;

        uint64 Id() const { return _id; }
        explicit operator bool() const { return _id != 0; }
        void Set(uint64 id)
        {
            if (!_id && id)
                _live->fetch_add(1, std::memory_order_relaxed);
            else if (_id && !id)
                _live->fetch_sub(1, std::memory_order_relaxed);
            _id = id;
        }

    private:
        std::atomic<std::size_t>* _live;
        uint64 _id = 0;
    };

    /// One member's part of the plan. It lasts as long as the member's place in the run, and ends with its death.
    struct Member
    {
        Member();

        OpenOrder Hop;
        OpenOrder Approach;
        std::map<uint32, uint32> Cooldowns;     // link id -> the ms it may next be taken
        uint32 ProbeMs = 0;                     // when it last asked the pathfinder from a mouth
        uint32 ApproachProbeMs = 0;             // and outside every mouth
        uint32 RunBackProbeMs = 0;              // the same two for a recovery's run-back: another asker's probe with another
        uint32 RunBackApproachMs = 0;           // target does not spend them
        BotCrossRules::Point StoodAt;           // the stall probe's sample: where it stood, and when it last moved a yard
        uint32 MovedMs = 0;
        uint32 TankWaitMs = 0;                  // its last row on a link it leaves to its tank
    };

    /// One run's part: the use link its tank last crossed, and when. A member still on that link's near side is parted from the
    /// party and walks into the mouth (`FollowUseLink`).
    struct Party
    {
        uint32 TankLinkId = 0;
        uint32 TankLinkMs = 0;
    };

    /// The navmesh islands of the instance that hold a link's mouth or a planned target: the island of each polygon. Flooded
    /// again after a minute, as a polygon ref and a flood bounded by an unloaded tile change with the map's loaded tiles.
    struct NavIslands
    {
        uint32 BuiltMs = 0;
        uint32 Count = 0;
        std::unordered_map<uint64, uint32> ByPoly;
    };

    /// The lane's state on a controller.
    struct State
    {
        std::map<ObjectGuid, Member> Members;   // bot-state: owner State
        std::map<ObjectGuid, Party> Parties;    // bot-state: owner State
        NavIslands Islands;
        uint32 LastPlanMs = 0;
    };

    /// The controller's tick: drops the records of members with no place here, closes the orders nobody holds any more and
    /// writes the order rows.
    static void Plan(BotInstanceController& controller, InstanceMap* map);

    // ---- the member's tick ------------------------------------------------------------------------------------------------

    /// While \a bot has a hop in flight, own its tick: emit its spline again, use the link's object, and end the hop at the far
    /// mouth or on its deadline. A hazard's escape or a wipe outranks the hop: it is dropped and the tick handed back. True
    /// while a hop is (or was, this tick) in flight.
    static bool Execute(BotInstanceController& controller, Player* bot, BotDungeonMgr::Run const& run, uint32 now, bool movementOverridden);

    /// The dead-end probe: a chase the pathfinder cannot route stops the bot where it stands before any march site is reached,
    /// so a bot that stood in place for `BotCrossRules::STALL_MS` asks for the crossing here, against the creature it cannot
    /// close on or the guide point it walks to. True when a hop was given.
    static bool StallProbe(BotInstanceController& controller, Player* bot, BotDungeonMgr::Run& run, uint32 now, bool movementOverridden);

    /// The crossing, for a bot in a link's mouth: gives the hop when the walk to (\a tx, \a ty, \a tz) does not reach it
    /// (`BotCrossRules::TakeOf`), or stands the tank in a use link's mouth until its party has closed up. False in every other
    /// case, so the walk goes on. \a asker names the caller in the rows.
    static bool TryCross(Player* bot, float tx, float ty, float tz, char const* asker);

    /// The walk to a link's near mouth, for a bot outside every mouth whose own path to (\a tx, \a ty, \a tz) stops short: true
    /// while the bot walks there (the caller moves it nowhere). \a targetGuid: the creature a chase asks for.
    static bool TryApproach(Player* bot, float tx, float ty, float tz, char const* asker, ObjectGuid targetGuid = ObjectGuid::Empty);

    /// Drops \a bot's held approach (a released row naming \a why); false when it held none.
    static bool DropApproach(Player* bot, char const* why);
    /// Ends \a bot's held chase approach without a cooldown; false when it held none.
    static bool ReleaseChaseApproach(Player* bot, char const* why);

    // ---- what the other lanes ask -------------------------------------------------------------------------------------------

    /// Whether \a bot has a hop in flight: nothing else moves it then.
    static bool IsCrossing(Player const* bot);
    /// Whether the tank of \a member's run has used a use link's object and waits to be taken across: a member in that mouth
    /// uses it too (`TryCross`).
    static bool TankUsesLink(Player const* member);
    /// Whether \a bot walks to a link's near mouth.
    static bool IsApproaching(Player const* bot);
    /// Whether \a bot's own walk to (\a tx, \a ty, \a tz) stops short, so that only a link gets it there.
    static bool NeedsLink(Player* bot, float tx, float ty, float tz);
    /// The yards \a member still has to \a other over the link whose near mouth it walks to, as the crow flies on both sides (-1: it walks to none).
    static float YardsOverLink(Player const* member, Player const* other);
    /// Whether \a member walks to a near mouth in which \a other stands.
    static bool ApproachesMouthOf(Player const* member, Player const* other);
    /// Whether \a tank crosses a link, walks to one or stands in the near mouth of a use link.
    static bool IsAtLink(Player const* tank);

    /// A use link that owns a follower's movement. `InMouth`: the run's anchor stands in the link's near mouth, so the
    /// follower's stop lies inside that mouth. `Crossed`: the tank used the link and the follower is parted on the near side: it
    /// walks into the mouth and crosses. `Approach`: the member holds an approach.
    struct UseLinkHint
    {
        enum Kind : uint8 { None, InMouth, Crossed, Approach } What = None;
        uint32 LinkId = 0;
        float Nx = 0.0f, Ny = 0.0f, Nz = 0.0f;
        float Radius = 0.0f;
    };
    static UseLinkHint FollowUseLink(Player const* member, Player const* anchor);

    // ---- the state's ends ---------------------------------------------------------------------------------------------------

    /// Drops \a bot's record and closes its open orders: it left its run, its run ended, or it died.
    static void Forget(BotInstanceController& controller, ObjectGuid bot);
    /// Takes \a bot's record out for its run's next instance: its open orders end here, as the way they were given for stays
    /// behind.
    static Member Take(BotInstanceController& controller, ObjectGuid bot);

private:
    using Run = BotDungeonMgr::Run;
    using Link = BotNavLinks::Link;

    /// The use link the tank of \a run has used and is not across yet; 0: none.
    static uint32 TankUses(BotInstanceController& controller, Run const& run);
    /// Whether the tank of \a run crosses, or walks to, a use link whose far mouth is by \a at.
    static bool TankComesTo(BotInstanceController& controller, Run const& run, BotCrossRules::Point const& at);

    /// The mouth a bot stands in, or one it may walk to: the link, its near mouth and its far one.
    struct Way
    {
        Link const* Of = nullptr;
        BotCrossRules::Point Near;
        BotCrossRules::Point Far;
    };
    /// A chain of links to the target's island: its first crossing, its length and the row's text.
    struct Chain
    {
        Way First;
        std::size_t Hops = 0;
        std::string Trail;
    };
    /// A near mouth chosen for an approach.
    struct Choice
    {
        Way To;
        bool LongWalk = false;
        bool Chained = false;
        float FarGap = 0.0f;
        uint32 Considered = 0;
        std::string UseRefusal;         // why the last use link considered was refused (the `stalled` ask's row)
    };

    /// \a member's open order of \a slot, or null (the slot is emptied when its order is gone).
    static BotOrder::Order* OrderOf(BotOrder::Board& board, OpenOrder& slot);
    /// Closes the order of \a slot, if any, and empties it.
    static void Close(BotOrder::Board& board, OpenOrder& slot, BotOrder::OrderState state, BotOrder::Reason why, uint32 now);
    /// Gives \a order to its bot, taken at once as it is decided in the member's own tick.
    static void Give(BotOrder::Board& board, OpenOrder& slot, BotOrder::Order&& order, uint32 now);

    static bool PlanChain(BotInstanceController& controller, Member const& member, Player* bot, BotNavLinks::Links const& links,
        BotCrossRules::Point const& to, uint32 now, Chain& chain);

    /// The mouth \a bot stands in, its link's cooldown clear.
    static Way MouthOf(Member const& member, Player const* bot, BotNavLinks::Links const& links, uint32 now);
    /// Whether the walk to \a to needs the link of \a way; \a trail receives the chain that decided it.
    static bool NeedsCrossing(BotInstanceController& controller, Member const& member, Player* bot, BotNavLinks::Links const& links,
        Way const& way, BotCrossRules::Point const& to, bool chase, uint32 now, std::string& trail);
    /// Whether the client's ground rules let the hop of \a way be launched; a refusal writes its row, cools the link down and
    /// ends the approach that led here.
    static bool HopAllowed(BotInstanceController& controller, Member& member, Player* bot, Way const& way, bool viaMouth, char const* asker,
        uint32 now);

    /// Goes on with the approach \a bot holds: true while it walks; false when it ended.
    static bool HoldApproach(BotInstanceController& controller, Member& member, Player* bot, BotCrossRules::Point const& to, char const* asker,
        ObjectGuid targetGuid, uint32 now);
    /// The near mouth to walk to for \a to, given what the bot's own walk leaves; `To.Of` is null for none.
    static Choice ChooseMouth(BotInstanceController& controller, Member const& member, Player* bot, BotNavLinks::Links const& links,
        BotCrossRules::Point const& to, BotCrossRules::OwnWalk const& own, bool chainAsk, uint32 now, Chain& chain);
    static void WalkToMouth(Player* bot, BotCrossRules::Point const& point);

    static void ExecuteUse(BotInstanceController& controller, Member& member, Player* bot, uint32 now);
    static void ExecuteSpline(BotOrder::Order& hop, Player* bot, uint32 now);

    /// The open orders of every instance, by step.
    static std::atomic<std::size_t> HopsLive;
    static std::atomic<std::size_t> ApproachesLive;
};

// The state under a name a header declares without this one.
struct BotCrossState : BotCrossOrders::State { };

#endif // TRINITYCORE_BOT_CROSS_ORDERS_H
