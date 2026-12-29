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

#ifndef TRINITYCORE_BOT_PULL_CHAIN_ORDERS_H
#define TRINITYCORE_BOT_PULL_CHAIN_ORDERS_H

#include "BotOrderBoard.h"
#include "BotPullChain.h"
#include "BotPullChainRules.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <map>
#include <mutex>
#include <optional>
#include <vector>

class BotInstanceController;
class InstanceMap;
class Player;
class SpellInfo;
class Unit;
struct BotDungeonRun;

/// The pull chain lane of the instance's order board: what the members do while the puller draws a chained pull
/// (`bot_dungeon_pull_chain`) and once its pack is at the stand. The puller's own walk is `BotPullApproachOrders`'.
///
/// A member holds at the gather's wait point (`Wait`), which follows the puller's trail; the tagger of a `Party` stand goes
/// for its tag creatures first and brings them there (`Tag`); from the stand on the damage dealers fight the pack stacked on
/// the tank (`Stack`). A member's order is given and carried out on its own tick with the controller held; the controller's
/// tick closes the orders of a gather that is over. The rules are `BotPullChainRules`, the chain's state is `Run::Chain`.
class TC_GAME_API BotPullChainOrders
{
public:
    using Run = BotDungeonRun;

    struct State
    {
        uint32 LastPlanMs = 0;
    };

    /// The controller's tick: closes the orders whose gather or fight is over and drops the old records.
    static void Plan(BotInstanceController& controller, InstanceMap* map);

    /// A chained gather's stand (`bot_dungeon_chain_stand`, the guide's `stand chain` lines).
    using ChainStandKind = BotPullChain::StandKind;
    using ChainStand = BotPullChain::Stand;
    /// The rotation gate `pull_gather`: 1 while the tank of `bot`'s run pulls a chained gather (drawing the chain's creatures
    /// or bringing them back to the members' wait point), 2 while it stands there for the pack to close on it or waits before a
    /// jailer's leg (`BotPullJail`), 0 otherwise.
    /// Every member of the run reads it (the healer plans its stand heals on it).
    static uint32 PullGatherPhase(Player* bot);
    /// Whether \a bot, a damage dealer, keeps its strikes back while its tank draws a chained gather out of its company: the tank holds the
    /// creatures by a blow or two, and a cast on the way costs the member the way.
    static bool KeepsUpWithDraw(Player* bot);
    /// The same for the party's healer: it goes with the draw and heals from the walk, with no creature of its own to strike and no cast that
    /// stands for a member in good health.
    static bool HealerKeepsUpWithDraw(Player* bot);
    /// The rotation gate `stand_ms`: the milliseconds since the stand of `bot`'s run's chained gather with a guide stand
    /// began (the puller reached it; at least 1), while that chain still gathers or fights; 0 otherwise. Every member reads
    /// it: the rotations hold their major cooldowns while the gather is drawn and spend them from the stand's start.
    static uint32 PullStandMs(Player* bot);
    /// (Re)load `characters.bot_dungeon_pull_chain` with the boons: the spawns each chained pull of a map gathers.
    static void LoadPullChains(bool reload = false);
    /// (Re)load `characters.bot_dungeon_chain_stand` (with the pull chains).
    static void LoadChainStands(bool reload = false);
    /// The stand line of \a chain on \a mapId; a `None` kind when the guide gives none.
    static ChainStand ChainStandOf(uint32 mapId, uint32 chain);
    /// The spawns of \a chain on \a mapId in the guide's order (`bot_dungeon_pull_chain`); empty when none.
    static std::vector<uint64> PullChainSpawns(uint32 mapId, uint32 chain);
    /// The pull chain \a spawnId is on in \a mapId for a run on the route of id \a route (0: none).
    static uint32 PullChainOf(uint32 mapId, uint32 route, uint64 spawnId);
    /// The lock of the pull chain tables, for a caller that reads more than one of them as one set.
    static std::unique_lock<std::recursive_mutex> LockChainTables();
    /// Spawn id -> chain for a run on the route of id \a route in \a mapId, null when none; valid while `LockChainTables` is held.
    static std::map<uint64, uint32> const* ChainsOnRoute(uint32 mapId, uint32 route);

    // ---- the members' tick ------------------------------------------------------------------------------------------

    /// While the tank gathers a chained pull, a member (not the tank) walks up the tank's trail to the wait point
    /// (`TrailStep`) and fights only what already fights the party: true while the gather owns its movement (it moves it).
    static bool OwnsMovement(Player* bot);
    /// Whether the gather holds \a bot at its wait point while the puller still draws (`OwnsMovement` before the stand), read without moving it.
    static bool WaitsForDraw(Player const* bot);
    /// Whether \a creature is the prison that holds the puller of \a bot's run: the members leave the wait point to break it.
    static bool HoldsPuller(Player const* bot, Creature const* creature);
    /// Whether \a creature is the prison that holds a living member of \a bot's party, \a bot included.
    static bool HoldsMember(Player const* bot, Creature const* creature);
    /// Whether \a creature, fighting \a bot's party during its chained gather, stands within the members' fight reach of
    /// \a bot's wait point (`BotPullChainRules::FIGHT_YD`) and \a bot is there as well: a melee member fights it there, and one still
    /// on its way walks on.
    static bool FightReach(Player* bot, Unit* creature);
    /// Whether \a bot, a member other than the tank, is in a chained pull (gathering or fighting it): its damage goes to
    /// the creature with the most health fighting the party first (`BotAI::ChainFocusPick`).
    static bool PullFocus(Player* bot);
    /// Once a chained gather reached its stand (`StandAtMs`), while the pack closes on the tank or is fought there: the
    /// tank's position, where the pack stacks, and \a bot's `Stack` order. False before the stand, after the fight, or with
    /// the tank dead. The damage dealers' chain focus (`BotAI::ChainFocusPick`) takes a creature in that stack before one
    /// outside it.
    static bool StackAnchor(Player* bot, Position& anchor);
    /// Whether \a bot is the tagger of its run's chained gather (the guide's `stand chain N party ... tag` spawns) and
    /// is away from the stand: it tags its packs and brings them to the stand, and the party assist leaves it alone.
    static bool Tagging(Player* bot);
    /// Whether \a bot is the tagger of its run's chained gather while that gather is drawn or fought, near the stand or not.
    static bool IsTagger(Player* bot);
    /// Whether \a bot has a creature of its run's chained gather to tag now.
    static bool Tags(Player* bot);
    /// Whether the puller of \a bot's run left a fight for the next pull and it still runs (`Run::PullState::Leftover`):
    /// the members stay on what they fight, and neither pack focus takes them off it.
    static bool LeftoverRuns(Player* bot);

    // ---- the puller's tick ------------------------------------------------------------------------------------------

    /// Extends the gather's trail with the tank's position and moves the members' wait point up it.
    static void TrailStep(Player* bot, Run& run, uint32 now);
    /// The gather's stand at the puller: the members' wait point moves to the newest trail point at least
    /// `BotPullChainRules::STAND_BACK_YD` behind it that stands clear, else to the puller's own spot; returns its distance.
    static float StandAt(Player* bot, Run& run);
    /// A `Party` stand's members' wait point, from the puller's walk back to it: their stop point until the stand is clear of
    /// every creature not fighting the party, the stand from then on.
    static void PartyWait(Player* bot, Run& run);
    /// Whether a member standing at \a x, \a y, \a z is outside every creature's aggro radius that does not fight the
    /// party (the chain's un-engaged creatures included).
    static bool PointClear(Player* bot, Run const& run, float x, float y, float z, std::vector<ObjectGuid> const* exclude = nullptr,
        float lessYd = 0.0f, uint64* by = nullptr);
    /// Ends the gather: the pack becomes what fights the party, and the chain is fought from here on.
    static void End(Player* bot, Run& run, uint32 now, char const* reason);
    /// The preference of \a bot's ranged tag (0 first; the list's size: none), the stand tagger's choice
    /// (`BotPullApproachOrders`).
    static uint32 RangedTagRank(Player* bot);
    /// The ranged spell \a bot tags a chain's tag creature with (null: none; the tag is a body pull).
    static SpellInfo const* RangedTag(Player* bot);
    /// The spell of \a bot that redirects its threat to another member (null: none).
    static SpellInfo const* ThreatRedirect(Player* bot);
    /// Casts \a bot's threat redirect at \a run's tank, once a chain.
    static void RedirectToTank(Player* bot, Run& run);
    /// Whether the gather moves \a run's tank (the pull-walk orders): it holds no spot meanwhile.
    static bool MovesTank(Run const& run);
    /// The tank of a gathered pack steps it out of a pile of ground areas, unless the stand lane does; true while it steps.
    static bool StepsOffGround(BotInstanceController& controller, Player* tank, Run& run);

    /// The members' wait point.
    static Position WaitOf(Run const& run);
    /// Where \a bot, a member, waits: the stand once its walk there takes no less than what the puller still has to walk, draws
    /// included, so that it arrives with it, and it has a way there (`BotPullChainRules::HasWay`); else the shared wait point. No creature the gather leaves out may reach the stand,
    /// and it stops short of one the puller has still to draw. One a drawn creature goes for goes to the puller (`ToPuller`).
    static Position MemberWaitOf(Player* bot, Run& run);
    /// Whether \a bot is the member that stays in reach of a caster the puller left behind (`BotPullChainRules::KeptNear`, `StayerOf`); looked at
    /// again every `PULLER_WAY_MS`.
    static bool ToCaster(Player* bot, Run& run);
    /// Whether damage dealer \a bot goes to the known place of a stand at the puller by its own way while the puller draws; its way there is
    /// looked at again every `OWN_WAY_MS`.
    static bool AheadToStand(Player* bot, Player* tank, Run& run);
    /// The yards of \a bot's own walked way to \a stand when it takes it (`BotPullChainRules::TakesOwnWay`), else -1; \a step: the point
    /// of it the member walks to next.
    static float OwnWayYd(Player* bot, Run const& run, Position const& stand, float trailYd, Position& step,
        float clearYd = BotPullChainRules::OWN_WAY_STAND_YD);
    /// Looks for \a bot's own way to the point behind the puller where the trail there bends (`BotPullChainRules::LooksForShortWay`).
    static void ShortWay(Player* bot, Run& run);

    /// How long \a run's gather has run at \a now.
    static BotPullChainRules::GatherClock ClockOf(Run const& run, uint32 now);

    /// The puller's trail while the member \a bot goes with it along that trail, null otherwise.
    static std::vector<Position> const* FollowedTrail(ObjectGuid bot, Run const& run);

private:
    /// The puller of \a run while a prison holds it; null for itself.
    static Player* ImprisonedPuller(Player const* bot, Run const& run);
    /// The member the puller stands for (`BotPullJail::Wait::Member`) while a prison holds it; null: none, or \a bot itself.
    static Player* HeldMember(Player const* bot, Run const& run);
    /// Whether \a bot, a creature on it, goes to the puller (`BotPullChainRules::GoesToPuller`); the point it walks to first is kept
    /// in the run (`State::MemberWay::PullerStep`).
    static bool ToPuller(Player* bot, Run& run);
    /// The same while the puller holds its stand (`BotPullChainRules::GoesToHeldPuller`).
    static bool HeldToPuller(Player* bot, Run& run);
    /// Whether \a bot stops on its way to the place \a stand of a gather, ahead of its healer or, a healer itself, of those it heals
    /// (`BotHealerReach::WaitsOnWayBack`).
    static bool WaitsToCloseUp(Player* bot, Run& run, Position const& stand);
    /// How \a bot gets to a `Party` stand: the yards up the tank's trail and whether that leads nearer (`BotPullChainRules::TrailLeads`);
    /// its own way is looked at again when due (`State::MemberWay`).
    static void WayToStand(Player* bot, Run& run, float& trailYd, bool& trailLeads);
    using ChainStep = BotOrder::ChainStep;

    static BotPullChainRules::Phase PhaseOf(Run const& run);
    static BotOrder::Order* OpenOf(BotOrder::Board& board, ObjectGuid bot, ChainStep step);
    /// \a bot's open order of \a step for the gather \a run is in, issued when it has none.
    static BotOrder::Order& Ask(BotInstanceController& controller, Player* bot, Run const& run, ChainStep step, uint32 now,
        Unit const* target = nullptr, uint32 spell = 0);
    static void Close(BotInstanceController& controller, ObjectGuid bot, ChainStep step, BotOrder::OrderState state, BotOrder::Reason why,
        uint32 now);

    /// The tagger's step: goes for the next tag creature not fighting the party yet; false when none is left (it walks to
    /// the stand like the other members).
    static bool TagStep(BotInstanceController& controller, Player* bot, Run& run);
    /// The walk to the tag creature and the tag itself: the ranged spell \a rangedTag, or the walk into its aggro radius.
    static void GoTag(BotInstanceController& controller, Player* bot, Run& run, Creature* target, SpellInfo const* rangedTag, uint32 now);
    /// The member's walk to the wait point, up the tank's trail.
    static void WalkToWait(Player* bot, Run const& run, Position const& wait);
};

// The state under a name a header declares without this one.
struct BotPullChainState : BotPullChainOrders::State { };

#endif // TRINITYCORE_BOT_PULL_CHAIN_ORDERS_H
