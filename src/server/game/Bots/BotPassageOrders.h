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


#ifndef TRINITYCORE_BOT_PASSAGE_ORDERS_H
#define TRINITYCORE_BOT_PASSAGE_ORDERS_H

#include "BotDungeonMgr.h"
#include "BotDungeonRoute.h"
#include "BotPassageRules.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include "UnitDefines.h"
#include <map>
#include <optional>
#include <set>
#include <vector>

class BotInstanceController;
class Creature;
class Map;
class Player;

/// The passage lane of the instance's order board: the party walks past creatures its route leaves standing, or fights later, where
/// no way leads round them. The dungeon guide's tables name each passage (`bot_dungeon_passage`: the route pull it comes before, the points
/// of the way, the creatures passed and the means in the order they are tried). The puller takes no pull past an open passage (`Cut`);
/// once it is the next thing on the route the party gathers at the way's first point out of combat, one member's means takes effect, and
/// everybody walks the way at one pace. Meanwhile no member attacks, casts or follows (`HoldsBot`). When no means serves or one fails, the
/// next is tried and at last the pack is given to the puller (`BotForcesOrders::TakeWay`), unless its creatures are on no pull of the route.
class TC_GAME_API BotPassageOrders
{
public:
    using Run = BotDungeonMgr::Run;

    struct MeansRow
    {
        BotPassageRules::Means Kind = BotPassageRules::Means::Walk;
        uint32 Spell = 0;               // the concealment a member casts; of a lure what takes the member out of the creature's sight
        uint64 HoldSpawn = 0;           // the creature a member holds or lures
        uint32 TurnSpell = 0;           // cast on the walk by the member that conceals the party: it turns the creatures to `Turn`; of a lure what
                                        // keeps the member from the creature's blows, its own spell or another member's
        BotPassageRules::Point Turn;    // of a lure the place the member draws the creature to (none: it walks up to the creature)

        bool DrawsAside() const { return Kind == BotPassageRules::Means::Lure && (Turn.X || Turn.Y); }
    };
    struct Passage
    {
        uint32 Difficulty = 0;
        uint32 Route = 0;
        uint32 Id = 0;
        uint32 BeforePull = 0;
        uint32 CalmMs = 0;              // what has to be left of the time without the dungeon's hazard at the way's end (0: the walk to a shelter)
        std::vector<BotPassageRules::Point> Way;
        std::vector<uint64> Spawns;
        std::vector<MeansRow> Means;
    };

    /// (Re)loads the guides' passages; the number of them.
    static uint32 LoadTable();

    /// Takes the pulls that come after an open passage off \a pending (indexes into \a route.Pulls); a passage before the first of them
    /// is the party's next thing, and one on its way that stayed open behind a pull already done is too (`BotPassageRules::ComesDue`). Whether
    /// a passage is next.
    static bool Cut(BotInstanceController& controller, Player* tank, Run const& run, BotDungeonRoute::Route const& route, std::vector<std::size_t>& pending);
    /// The yards from \a tank to where the passage that is the party's next thing begins; below 0 with none.
    static float DueYd(BotInstanceController& controller, Player* tank, Run const& run);
    /// Walks \a tank to where the passage that is the party's next thing begins, while the last creatures of a fight die behind it
    /// (`Run::PullState::Leftover`); false when it stands there or no such passage or fight is open.
    static bool WalksToDue(BotInstanceController& controller, Player* tank, Run const& run);
    /// Whether an open passage is the party's next thing: no route pull is left before it.
    static bool ComesNext(BotInstanceController& controller, Player* tank, Run& run);
    /// Whether a passage before the route pull \a pull is still open.
    static bool OpenBefore(BotInstanceController& controller, Player* tank, Run const& run, uint32 pull);
    /// Whether a passage of \a run's route leads past \a creature, before or behind the party.
    static bool LeadsPast(Run const& run, Creature const* creature);
    /// Gives up the passages still ahead of \a tank that lead past \a pack, which is fought instead: \a beforePull is the first pull they lead
    /// to, 0 when each is behind the party. False when one is under way or leads past other creatures no other open passage leads past. With
    /// \a judge only nothing changes.
    static bool GiveUp(BotInstanceController& controller, Player* tank, Run const& run, std::vector<Creature*> const& pack, bool judge, uint32& beforePull);
    /// Whether the next thing of the party is a passage near \a tank: the puller stands until the lane walks it.
    static bool HoldsPuller(BotInstanceController& controller, Player* tank, Run const& run, uint32 now);

    /// The controller's tick: opens, steps and ends the passages.
    static void Plan(BotInstanceController& controller, Map* map);
    /// \a bot's tick (the controller held): its walk and its means. True while the lane owns the bot's movement.
    static bool Execute(BotInstanceController& controller, Player* bot, Run const& run, uint32 now, bool movementOverridden);
    /// Whether \a bot is on a passage: it does not attack, cast or follow.
    static bool HoldsBot(Player const* bot);
    /// \a bot's place at the start of the passage its party gathers for, while it is not there yet.
    static std::optional<Position> GathersAt(BotInstanceController& controller, Run const& run, Player const* bot);
    /// Whether the party of \a run is on its way: past the start, where it waited for the calm that holds the walk.
    static bool Underway(BotInstanceController& controller, Run const& run);
    /// Whether (\a x, \a y) lies behind creatures of \a run's route that \a bot has passed and that still stand there without a fight.
    static bool PassedBefore(BotInstanceController& controller, Player const* bot, Run const& run, float x, float y);
    /// Whether \a bot's passage lays a concealment or walks under it, which a cast of its own would take off, or lures a creature, whose fight
    /// a cast on the member that lures it would share.
    static bool CastUncovers(Player const* bot);

    struct MemberWalk
    {
        uint64 OrderId = 0;
        std::size_t Next = 1;           // the point it walks to
        std::size_t SentTo = 0;         // and the one its last move went to
        float SpotX = 0.0f;             // its place at the start
        float SpotY = 0.0f;
        float NearestYd = -1.0f;        // the nearest it came to a creature it passes
        bool Waits = false;
        float SpotYd = -1.0f;           // the nearest it came to that place, and since when it came no nearer
        uint32 StillMs = 0;
        bool Stands = false;            // it is there (`BotPassageRules::StandsAt`)
    };
    struct Active
    {
        Passage Of;
        BotPassageRules::Step At = BotPassageRules::Step::Gather;
        uint32 SinceMs = 0;
        uint32 StepMs = 0;
        std::size_t Means = 0;          // the means row in use
        ObjectGuid Caster;
        ObjectGuid Held;                // the creature under a crowd control
        uint32 TryMs = 0;               // the caster's last try
        bool Cast = false;
        bool Turned = false;            // the creatures were turned away from the way
        bool Leaps = false;             // the concealment lasts for the walk only with the members' speed abilities and leaps
        bool Sped = false;              // and those it needs are ready: the concealment may be laid
        uint32 WaitMs = BotPassageRules::COOLDOWN_WAIT_MS;  // the means' cooldowns are waited for this long
        ObjectGuid Guard;               // the member that casts the lure's `TurnSpell`
        uint32 NoticedMs = 0;           // the lured creature fights since then
        bool DropDue = false;           // it is to drop out of the creature's sight
        uint32 DroppedMs = 0;           // the member dropped out of its sight then
        bool LureLeft = false;          // the member left the place it drew the creature to
        std::set<std::size_t> Tried;
        uint32 PlacedMs = 0;            // everybody stands at the start since then
        bool Settles = false;           // the wait for a member's damage is in the log
        uint32 HazardMs = 0;            // the gathering's time spent waiting for the dungeon's hazard to pass
        uint32 TickMs = 0;              // when that was last counted
        bool HazardWaits = false;       // the wait is in the log
        uint32 PatrolMs = 0;            // the time since the party at the start first waited for a patrol at the way's end
        uint32 PatrolLookMs = 0;        // when that was last asked, and the answer
        bool PatrolComes = false;
        bool PatrolWaits = false;       // the wait is in the log
        std::size_t From = 0;           // the way's point at which the means takes effect
        bool Nears = false;             // the party has gathered at the start and walks to that point
        ObjectGuid Hurries;             // the member whose speed for the party the hazard's calm asks for: cast as the party sets out
        std::map<ObjectGuid, MemberWalk> Members;   // bot-state: owner Active
        std::map<ObjectGuid, ReactStates> Summons;  // bot-state: owner Active - the members' summons made passive, and what they were
    };
    struct Party
    {
        std::set<uint32> Over;          // the passages behind the party, or given up
        uint32 Due = 0;                 // the passage that comes next, as the puller read it at `DueMs`
        uint32 DueMs = 0;
        uint32 HeldSinceMs = 0;         // the puller stands for it since then
        uint32 NotBegun = 0;            // the passage the puller stood for in vain: its creatures are pulled
        uint32 OnWay = 0;               // the passage whose creatures the party's walk was asked about at `OnWayMs`, and the answer
        uint32 OnWayMs = 0;
        bool LeadsThrough = false;
        bool Walks = false;
        ObjectGuid Concealer;           // the member whose concealment is on the party after its passage, and the spell
        uint32 ConcealSpell = 0;
        Active Now;
    };
    struct State
    {
        uint32 LastPlanMs = 0;
        std::map<ObjectGuid, Party> Parties;   // bot-state: owner State
    };

private:
    /// Whether \a tank's walk to the party's next goal - the pull \a next, the guide's step with none - leads into the reach of a creature of
    /// \a passage, near enough to its start for the puller to wait there.
    static bool OnWay(Player* tank, Run const& run, Party& party, Passage const& passage, BotDungeonRoute::Pull const* next);
    /// \a bot's summons strike nothing during the passage: they are passive, and a totem whose spell reaches a passed creature is dismissed.
    static void QuietSummons(Player* bot, Active& active);
    static void ReleaseSummons(Map* map, Active& active);
    static void Turn(Player* bot, Run const& run, Active& active, uint32 now);
    /// The member that lures walks to the creature until it notices it, on along the way, and drops out of its sight. With a place beside the way
    /// (`DrawsAside`) it taunts the creature from there, faces it while the others run past, and leaps after them. True while it moves by this.
    static bool Lure(Player* bot, Run const& run, Active& active, uint32 now);
    /// Every member's place round \a point of the way: the start, or where the means takes effect.
    static void Place(Active& active, std::size_t point);
    static void Begin(BotInstanceController& controller, Player* tank, Run const& run, Party& party, Passage const& passage, uint32 now);
    /// The creatures of \a passage no other open passage to the same pull leads past.
    static std::vector<uint64> OwnSpawnsOf(BotInstanceController& controller, Player* tank, Run const& run, Passage const& passage);
    static bool Choose(BotInstanceController& controller, Player* tank, Run const& run, Party& party, uint32 now);
    static void Advance(BotInstanceController& controller, Player* tank, Run& run, Party& party, uint32 now);
    static void End(BotInstanceController& controller, Player* tank, Run& run, Party& party, BotPassageRules::Result result, uint32 now);
    /// Gives the creatures of a passage that ended with \a result to the puller, before the pull it led to; what became of that (empty: left alone).
    static char const* GivePull(BotInstanceController& controller, Player* tank, Run& run, Passage const& passage, BotPassageRules::Result result);
    /// The concealment left from a passage that is over ends with the first fight (`BotPassageRules::EndsConcealment`).
    static void Uncover(Player* tank, Run const& run, Party& party);
};

// The state under a name a header declares without this one.
struct BotPassageState : BotPassageOrders::State { };

#endif // TRINITYCORE_BOT_PASSAGE_ORDERS_H
