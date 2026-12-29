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

#ifndef TRINITYCORE_BOT_PLACE_PLAN_H
#define TRINITYCORE_BOT_PLACE_PLAN_H

#include "BotHazardMgr.h"
#include "BotTurn.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <functional>
#include <utility>
#include <vector>

/// The places of a dungeon party, planned for all members together: one danger map (`DangerMap`) and one assignment over it
/// (`Assign`). The controller's place lane (`BotPlaceOrders`) fills both from the world and gives the places out as orders.
///
/// A member keeps its place while it is good: outside every danger that counts for it, outside the circle another member carries, and,
/// for a member the lane reports out of the healer's reach, back within it. A member that needs a place gets the cheapest one of rings
/// round itself and round its target. A place inside a danger is none; a walk that is still inside an area when it strikes is late, taken
/// only where every other is late too. The cost counts, in yards: the walk, ground that hurts on the way, the target's or the pack's reach
/// lost, the distance to the healer and to the tank past a slack, the tank's to the place of its gather, and another's carried circle.
///
/// The members are placed one after the other against the places already given - the tank, the bearers of a circle, the healer, the melee,
/// the ranged - and once more against all of them. Nothing here reads the world: `UsableFn` answers whether a member can walk to a point.
namespace BotPlacePlan
{
    /// Why a member gets a place.
    enum class Need : uint8
    {
        None,
        Hazard,     // it stands in a danger
        Carried,    // another member stands in the circle it carries
        Apart,      // it stands in the circle another member carries
        Muster,     // a cast that holds or throws every member is about to land, and it stands (or would land) away from the party's anchor
        Near,       // a cast that strikes an arc is about to begin, and it stands too far from its place to walk out of the arc while it is cast
        Reach       // the healer does not reach it (the healer: a member)
    };
    char const* NeedName(Need need);

    enum class Role : uint8 { Tank, Healer, Melee, Ranged };

    constexpr std::size_t MAX_MEMBERS = 5;
    constexpr uint8 EVERYONE = (1 << MAX_MEMBERS) - 1;

    /// One area that hurts whoever stands in it.
    struct Danger
    {
        /// Its place, shape and strike time (`StrikesInSec`, below 0: it hurts for as long as a member stands in it). The radius holds no
        /// member's combat reach.
        BotHazard::EscapeShape Shape;
        uint32 SpellId = 0;
        ObjectGuid Source;
        uint32 Spot = 0;
        uint8 Threatens = EVERYONE;     // the members (bit per index) no place inside it is given to
        uint8 Due = EVERYONE;           // of them, those that leave it now (an impact far off is left later)
    };

    using DangerMap = std::vector<Danger>;

    /// Ground on which a living creature that nobody has pulled notices a member (its notice range with a margin). No place lies on it, and no
    /// walk leads over that of one that stands; a patrol's (\a Walks) covers the stretch it walks in the time asked about, and `UsableFn`
    /// answers for a walk that crosses it.
    struct Sleeper
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        bool Walks = false;
    };

    struct Member
    {
        ObjectGuid Guid;
        Role Part = Role::Ranged;
        bool FightsInMelee = false;     // the tank, a melee dealer, a healer that strikes beside its target
        bool Ordered = true;            // a bot whose movement no other order owns; any other stands where it is
        bool CanMove = true;
        float X = 0.0f;
        float Y = 0.0f;
        bool HasGoal = false;           // it walks to its last place
        float GoalX = 0.0f;
        float GoalY = 0.0f;
        bool HasWay = false;            // the end of the walk it is on, which goes on after the step out
        float WayX = 0.0f;
        float WayY = 0.0f;
        float Speed = 7.0f;             // yards a second, off slowing ground
        float CombatReach = 1.5f;
        float CarriedYd = 0.0f;         // the radius of the circle it carries (0: none)
        bool Dying = false;             // out of the healer's reach and dead without a heal: its place back there is not bound to its victim
        bool OutOfReach = false;        // the healer does not reach it, or as the healer it does not reach a member (`CountsUnreached`)
        bool Asks = false;              // its own update found a danger it has to leave
        bool HasVictim = false;
        float VictimX = 0.0f;
        float VictimY = 0.0f;
        float VictimReachYd = 0.0f;     // its melee or casting reach, between the centres
        bool KeepsVictim = false;       // it strikes this one until it is dead: another creature in its reach is no substitute
        bool HasVictimFacing = false;   // the victim fights another member: a melee dealer stands out of its front
        float VictimFacing = 0.0f;
        std::vector<BotHazard::ReachDisk> Pack;     // the other creatures a melee member reaches from inside these
        bool HasHome = false;           // the tank: the place of the gather it fights
        float HomeX = 0.0f;
        float HomeY = 0.0f;
        bool HasArena = false;
        float ArenaX = 0.0f;
        float ArenaY = 0.0f;
        float ArenaRadius = 0.0f;
        std::vector<std::pair<float, float>> Refused;   // places its walk was refused to a short while ago
        bool Sent = false;              // another order sends it to a point of its own: it does not gather for a throw or an arc
    };

    /// A cast about to throw every member \a Yd straight away from (\a X, \a Y).
    struct Throw
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Yd = 0.0f;
        float InSec = -1.0f;            // until it lands (below 0: none is cast)
    };

    /// A cast about to begin at (\a X, \a Y) that strikes an arc reaching over the whole fight: it may go at any member, and whoever it goes at
    /// has the time of the cast to leave it.
    struct Arc
    {
        float X = 0.0f;
        float Y = 0.0f;
        float HalfRad = 0.0f;
        float CastSec = 0.0f;
        float BeginSec = -1.0f;         // until the cast begins (below 0: none comes)
    };

    /// An area whose edge no cast crosses: whoever stands in it reaches only the others in it, whoever stands outside only the others outside.
    struct Cloud
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
    };

    /// Whether the member is called back into the healer's reach: the healer when it does not reach the tank (\a tankUnreached), a ranged member the
    /// healer does not reach (\a unreached), but not one the party has sent out to a use (\a errand). It would walk there and back until the fight ends.
    /// A damage dealer that dies without a heal (\a dying) goes whatever it strikes or does.
    constexpr bool CountsUnreached(Role part, bool tankUnreached, bool unreached, bool errand, bool dying = false)
    {
        if (part == Role::Healer)
            return tankUnreached;
        return part != Role::Tank && unreached && (dying || (part == Role::Ranged && !errand));
    }

    /// Ground that slows whoever walks over it to \a RunShare of its speed.
    struct Slow
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        float RunShare = 1.0f;
    };

    struct Party
    {
        std::vector<Member> Members;    // MAX_MEMBERS at most
        std::vector<Slow> Slows;
        DangerMap Dangers;
        std::vector<Cloud> Clouds;
        std::vector<Sleeper> Sleepers;
        float HealYd = 38.0f;           // the healer's reach, with a margin
        float MusterInSec = -1.0f;      // until a cast lands that holds every member where it stands (below 0: none is near)
        bool HasMusterPoint = false;    // the anchor walks: where it is as that cast lands
        float MusterX = 0.0f;
        float MusterY = 0.0f;
        float ComingYd = 0.0f;          // the circle an enemy is about to put on a member that cast holds (0: none does)
        Throw Thrown;
        Arc Coming;
    };

    struct Config
    {
        float TriggerYd = BotHazard::COMBAT_TRIGGER_MARGIN;         // a member this near a danger's edge stands in it
        float ClearYd = BotHazard::COMBAT_SPOT_CLEARANCE;           // a place lies this far off every danger
        float CloseClearYd = BotHazard::CLOSE_SPOT_CLEARANCE;       // the same for a melee member beside lasting ground
        float CarriedClearYd = 2.0f;    // a bearer's place lies its circle and this from every other member
        float ReactSec = BotTurn::LengthSec();     // until a walk begins
        float HealSlackYd = 18.0f;      // no cost of a place this near the healer
        float MeleeSlackYd = 10.0f;     // the same from the tank, for a melee member
        float RangedSlackYd = 24.0f;    // and for a ranged member and the healer
        float ReachPastYd = 12.0f;      // a walk back into the healer's reach is at most the yards that are missing and this long
        float ReachWalkMaxYd = 30.0f;   // and never longer than this: a member farther off goes on toward its target
        float DyingWalkMaxYd = 50.0f;   // the longest of a member that dies without a heal
        float ReachStepYd = 3.0f;       // a place back in the healer's reach is at least this far: a shorter step changes nothing
        float HomeSlackYd = 4.0f;       // and to the place of the gather, for the tank
        float RefusedYd = 1.5f;         // a place this near a refused one is refused
        uint32 Queries = 8;             // the places asked of `UsableFn` per member and pass
        float MusterYd = 4.5f;          // a member this near the anchor stands with it as the holding cast lands
        float MusterSpanYd = 35.0f;     // a member farther from it than this does not go
        float MusterSlackSec = 2.5f;    // the walk to it begins this long before the last moment
        float ThrowApartYd = 28.0f;     // a member that lands farther than this from where the healer lands walks to the healer's side before a throw
        float ThrowCentreYd = 4.0f;     // nearer to the caster than this a step to the side turns the throw round
        float ThrowSlackYd = 22.0f;     // no cost of a landing this near the healer's
        float ArcSpareSec = 1.5f;       // of an arc's cast, not spent on the walk out: it is seen, the way bends round the caster
        float ArcSlackSec = 2.5f;       // the walk to its place begins this long before the last moment
        float GainYd = 2.0f;            // the second pass moves a place only for a gain of this much
    };

    /// Whether member \a member can walk to (\a x, \a y) and fight from there; \a pathYd receives the walk.
    using UsableFn = std::function<bool(std::size_t member, float x, float y, float& pathYd)>;

    /// Whether nothing leads member \a member to (\a x, \a y), past a wall or a drop: asked once a place was refused, and no query of `UsableFn`'s
    /// count.
    using CutOffFn = std::function<bool(std::size_t member, float x, float y)>;

    /// Notes in a member's query when the pools tick on it, asked once for a member that needs a place.
    using TicksFn = std::function<void(std::size_t member, BotHazard::EscapeQuery& query)>;

    struct Place
    {
        std::size_t Member = 0;
        Need Why = Need::None;
        float X = 0.0f;
        float Y = 0.0f;
        float WalkYd = 0.0f;
        float Cost = 0.0f;
        float DueSec = -1.0f;           // the first strike the member walks out of (below 0: none announced)
        bool Late = false;              // the walk does not end before it
    };

    /// \a member's query of the map: the dangers that threaten it, by its own combat reach.
    BotHazard::EscapeQuery QueryOf(Party const& party, std::size_t member, Config const& config);

    /// Whether the place (\a x, \a y) lies on a sleeper's ground.
    bool OnSleeper(Party const& party, float x, float y);
    /// Whether the straight walk to (\a toX, \a toY) leads over the ground of a sleeper that stands. One that begins on it may lead off it.
    bool CrossesSleeper(Party const& party, float fromX, float fromY, float toX, float toY);
    constexpr float STRAYED_YD = 2.0f;
    /// Whether a member \a nowYd from its place has gone off since the walk there was measured at \a travelYd: the place is not on its way any
    /// more and may lie across the danger it leaves.
    inline bool Strayed(float travelYd, float nowYd) { return nowYd > travelYd + STRAYED_YD; }

    /// The longest walk that answers a member \a awayYd from the healer (the healer: from the tank).
    float ReachWalkYd(float awayYd, float healYd, Config const& config, bool dying = false);

    /// The member the others gather on for a cast that holds them: the tank, else the healer; the count of members when there is neither.
    std::size_t MusterAnchor(Party const& party);
    /// Where the others gather: \a anchor's place, or where its walk has it as the cast lands.
    std::pair<float, float> MusterPoint(Party const& party, std::size_t anchor, std::vector<std::pair<float, float>> const& places);
    /// The distance from one another at which two held members miss each other's circle.
    float MusterApartYd(Party const& party, Member const& member);
    /// The member the others are thrown beside: the healer; the count of members when there is none or no throw is cast.
    std::size_t ThrowAnchor(Party const& party);
    /// How far apart members at (\a ax, \a ay) and (\a bx, \a by) land after \a thrown over level ground.
    float LandedApartYd(Throw const& thrown, float ax, float ay, float bx, float by);

    /// The distance from the place of \a arc up to which a member at \a speed walks out of it from its middle line while it is cast.
    float ArcNearYd(Arc const& arc, float speed, Config const& config);

    /// What member \a member needs at (\a x, \a y) with the others at \a places.
    Need NeedAt(Party const& party, std::size_t member, float x, float y, std::vector<std::pair<float, float>> const& places, Config const& config);

    /// Whether the edge of a cloud lies between (\a ax, \a ay) and (\a bx, \a by).
    bool Clouded(Party const& party, float ax, float ay, float bx, float by);

    /// The cost of a place of \a member at (\a x, \a y) with the others at \a places; \a late: the walk ends after a strike.
    float CostOf(Party const& party, std::size_t member, float x, float y, std::vector<std::pair<float, float>> const& places,
        BotHazard::EscapeQuery const& query, Config const& config, bool& late);

    /// The places of the members that need one, in the order they were given.
    std::vector<Place> Assign(Party const& party, Config const& config, UsableFn const& usable, CutOffFn const& cutOff = {},
        TicksFn const& ticks = {});
}

#endif // TRINITYCORE_BOT_PLACE_PLAN_H
