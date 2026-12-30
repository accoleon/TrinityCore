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

#include "BotBoonOrders.h"
#include "BotAI.h"
#include "BotCarryOrders.h"
#include "BotCompletionOrders.h"
#include "BotConfig.h"
#include "BotCrossOrders.h"
#include "BotEncounterBoss.h"
#include "BotGateOrders.h"
#include "BotGroupEvent.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotPerf.h"
#include "BotPrepOrders.h"
#include "BotPullerOrders.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotDungeonPrepRules.h"
#include "BotSteer.h"

// The party holds of the preparation lane: the entry settle, the human leash and the gather holds.

namespace
{
    using BotDungeonPrepRules::LeashStep;

    constexpr char const* HOLD_ENTRY = "entry_settle";
    constexpr char const* HOLD_LEASH = "human_leash";
    constexpr char const* HOLD_WALK = "walk";
    constexpr char const* HOLD_PULL = "pull";
    constexpr char const* HOLD_USE_LINK = "use_link";

    /// The gather radius of \a bot's group: `Bot.Dungeon.PartyGatherRadius` for a party of five, grown with the square
    /// root of the member count past five, so the area it holds grows with the bodies standing in it (a raid of 25
    /// gathers within 2.2 times the party's radius). A raid column walking behind its anchor is longer than a party's,
    /// and a party radius held it still every few yards.
    float GatherRadiusFor(Player const* bot)
    {
        float const radius = std::max(0.0f, sBotConfig->Dungeon.PartyGatherRadius);
        Group const* const group = bot ? bot->GetGroup() : nullptr;
        uint32 const members = group ? group->GetMembersCount() : 1;
        return members > 5 ? radius * std::sqrt(float(members) / 5.0f) : radius;
    }
    /// A walk hold, once begun, ends only when every member is within this fraction of the gather radius
    /// (12 yd -> 8 yd). Released at the radius itself, the anchor stepped on the tick a trailing follower crossed back
    /// inside it, the shape flipped to strung out again, and the party crept along with one member at the radius edge.
    /// A member standing on its arrived follow stop (`BotAI::StandsOnFollowStop`) releases at the full gather radius.
    constexpr float BOT_DUNGEON_WALK_RELEASE_FRACTION = 2.0f / 3.0f;
    /// The `use` link hold (the anchor in a use link's mouth, the Den's snow Ethereal Pyre) does not give up at
    /// the gather bound while a living member is still walking to it: the member holds a nav-link approach to that link's
    /// mouth, or cut its distance to the anchor by BOT_DUNGEON_USE_LINK_GAIN_YD within the last BOT_DUNGEON_USE_LINK_GAIN_MS
    /// or moved BOT_DUNGEON_USE_LINK_MOVE_YD from where it stood (a member walking round a winding corridor moves; one
    /// standing at a dead end does not). The hard bound
    /// is BOT_DUNGEON_USE_LINK_HOLD_MAX_MS from the hold's start: the Hoardmonger respawn to the snow pyre is about 600 yd
    /// of walk (about 90 s at run speed) plus the fights on the way, and the long approach itself is allowed 300 s
    /// (BotCrossRules::LONG_APPROACH_MS).
    constexpr float BOT_DUNGEON_USE_LINK_GAIN_YD = 5.0f;
    constexpr float BOT_DUNGEON_USE_LINK_MOVE_YD = 20.0f;
    constexpr uint32 BOT_DUNGEON_USE_LINK_GAIN_MS = 20000;
    constexpr uint32 BOT_DUNGEON_USE_LINK_HOLD_MAX_MS = 300000;
    /// A gather hold not asked for this long has ended (the run walked, fought or left the question):
    /// the next ask starts a new hold with a fresh bound. A hold asked every tick keeps its clock.
    constexpr uint32 BOT_DUNGEON_GATHER_HOLD_GAP_MS = 5000;
    /// A gather hold does not wait out its bound for a member that cannot come: a living bot member out of combat,
    /// not crossing a link and holding no nav-link approach, beyond the gather radius, that has not cut its distance to
    /// the holding anchor by BOT_DUNGEON_REGROUP_GAIN_YD within BOT_DUNGEON_REGROUP_STUCK_MS and whose own path to the
    /// anchor does not get there (NOPATH, or INCOMPLETE short of the polygon cap with its end beyond the gather radius)
    /// is put beside the anchor by the follow layer's teleport (`BotAI::RegroupUnstick`). A member with a walk or a link
    /// walks it.
    constexpr float BOT_DUNGEON_REGROUP_GAIN_YD = 5.0f;
    constexpr uint32 BOT_DUNGEON_REGROUP_STUCK_MS = 15000;
    /// One tick of a hold counts at most this against the bound of a member far behind.
    constexpr uint32 BOT_DUNGEON_FAR_TICK_MS = 1000;
    constexpr uint32 BOT_DUNGEON_REGROUP_PROBE_MS = 1000;   // a walk hold's stranded member is probed this often
    /// What counts as a *move* between the give-up's announcement and the end of
    /// its grace, in yards. The player's position is sampled against where she
    /// stood the moment the announcement was made, and any real delta voids the
    /// give-up - the user's own trigger, "one step is enough": movement is what a
    /// person answers a chat line with, and a player who is *trying* is not an
    /// absent one whatever her distance. A client that is not moving reports the
    /// same position, so the floor only has to clear a synced position's own
    /// rounding; it is not a speed, so even the shortest step clears it.
    constexpr float BOT_DUNGEON_HUMAN_LEASH_MOVE_YARDS = 0.5f;
    /// How often a strung-out party re-states its distances while it is strung
    /// out (the transition and the "gathered" line are logged at once).
    constexpr uint32 BOT_DUNGEON_COHESION_RELOG_MS = 20000;
    // The shape of the party is measured for its row this often.
    constexpr uint32 BOT_DUNGEON_COHESION_READ_MS = 250;
    /// How long the next pull is held for a member recovering from corpse recovery (`BotAI`'s
    /// `BOT_CORPSE_RECOVERY_DELAY_MS` is 4 s): the party does not open the next pack while one of
    /// its own is on the floor: a corpse that comes back into the same pack every 4 s freezes the
    /// run's kills. Twice the recovery delay covers the delay, the resurrection and a
    /// tick, and keeps a corpse that is *not* coming back (recovery off, or a member that cannot
    /// be revived) from holding the run for good.
    constexpr uint32 BOT_DUNGEON_RECOVERY_HOLD_MS = 8000;
}

void BotPrepOrders::TrackAway(BotInstanceController& controller, Map* map, Run& run, Player* puller, uint32 now)
{
    std::set<ObjectGuid> out;
    BotOrder::Board const& board = std::as_const(controller.OrderBoard());
    for (BotOrder::Order const& order : board.Of(BotOrder::OrderKind::Boon))
        if (order.Party == run.Group && order.Boon.Fetch && (!order.Boon.Passing || order.Boon.Detour) && BotOrder::IsOpen(order.State))
            out.insert(order.Bot);
    for (BotOrder::Order const& order : board.Of(BotOrder::OrderKind::Gate))
        if (order.Party == run.Group && order.Gate.Errand && BotOrder::IsOpen(order.State))
            out.insert(order.Bot);
    for (ObjectGuid const& guid : out)
        run.Gates.Away[guid] = now;
    std::erase_if(run.Gates.Away, [&](std::pair<ObjectGuid const, uint32> const& away)
    {
        Player* const member = ObjectAccessor::GetPlayer(map, away.first);
        return !member || !member->IsAlive() || !puller || !BotDungeonPrepRules::FetcherAway(out.count(away.first) != 0,
            member->GetExactDist2d(puller), BotDungeonPrepRules::FETCH_YARDS, getMSTimeDiff(away.second, now), BotDungeonPrepRules::FETCH_RETURN_MS);
    });
}

bool BotPrepOrders::PartyGathered(BotInstanceController& controller, Player* bot, Run const& run, GatherState& gather, std::string& outWorstName, float& outWorstDistance,
    uint32& outNear, uint32& outMembers, bool& outRecovering, std::string* outBlind, bool walk, uint32* outCrossing,
    Player** outWorst, float radiusOverride, Creature const* pull)
{
    BotPerf::Scope const perfGathered(BotPerf::Id::DungeonPartyGathered);
    float const radius = radiusOverride > 0.0f ? radiusOverride : GatherRadiusFor(bot);

    float const fullRadius = GatherRadiusFor(bot);

    // `BotSteer::UnitsEyesMeet(bot, member)`: the puller's eye is measured once per world tick and position, and a member
    // already asked about in this tick at the same position and eye height answers from the run's memo.
    SightMemoState& memo = gather.SightMemo;
    uint32 const tickMs = GameTime::GetGameTimeMS();
    float const eyeHeight = bot->GetCollisionHeight();
    if (memo.Viewer != bot->GetGUID() || memo.TickMs != tickMs || memo.X != bot->GetPositionX() || memo.Y != bot->GetPositionY()
        || memo.Z != bot->GetPositionZ() || memo.Height != eyeHeight)
    {
        memo.TickMs = tickMs;
        memo.Viewer = bot->GetGUID();
        memo.X = bot->GetPositionX();
        memo.Y = bot->GetPositionY();
        memo.Z = bot->GetPositionZ();
        memo.Height = eyeHeight;
        memo.EyeZ = BotSteer::EyeZ(bot->GetMap(), bot->GetPhaseShift(), memo.X, memo.Y, memo.Z, eyeHeight);
        memo.Entries.clear();
    }
    bool memoHit = false;
    auto const eyesMeet = [&](Player const* member)
    {
        float const mx = member->GetPositionX();
        float const my = member->GetPositionY();
        float const mz = member->GetPositionZ();
        float const mh = member->GetCollisionHeight();
        for (SightMemoEntry const& entry : memo.Entries)
            if (entry.Member == member->GetGUID() && entry.X == mx && entry.Y == my && entry.Z == mz && entry.Height == mh)
            {
                if (!memoHit)
                    BotPerf::CountActed(BotPerf::Id::DungeonPartyGathered);
                memoHit = true;
                return entry.Sees;
            }
        bool const sees = BotSteer::EyesMeet(bot->GetMap(), bot->GetPhaseShift(), memo.X, memo.Y, memo.EyeZ, member);
        memo.Entries.push_back({ member->GetGUID(), mx, my, mz, mh, sees });
        return sees;
    };

    outRecovering = false;
    if (outCrossing)
        *outCrossing = 0;

    Group* const group = bot->GetGroup();
    if (!group)
        return true;

    outNear = 1;               // the puller itself
    outMembers = 1;
    outWorstDistance = 0.0f;

    uint32 const now = getMSTime();

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        ++outMembers;

        // The healer that stays behind to drink comes after the party: the draw and a boss wait for it themselves (`RestHolds`).
        if (member->IsAlive() && RestsBehind(controller, run, member))
            continue;

        // A member away for the party's boon or a dungeon gate's spawn (`Gates.Away`) comes back by itself: the walk does not wait, and a
        // keyed run's pull only for one that is neither beside the puller nor ahead of it on the way to the pull.
        if (member->IsAlive() && run.Gates.Away.count(member->GetGUID())
            && !BotDungeonPrepRules::PullWaitsForFetcher(run.PullRoute.KeyLevel != 0, !walk, bot->GetExactDist2d(member), BotDungeonPrepRules::FETCH_YARDS,
                pull && (BotDungeonPrepRules::AheadToPull(!sBotRotationMgr->IsPartyHealer(member), member->IsInCombat(), member->GetExactDist2d(pull),
                    bot->GetExactDist2d(pull), GatherRadiusFor(bot))
                    || BotDungeonPrepRules::DrawnWithoutFetcher(!sBotRotationMgr->IsPartyHealer(member), member->IsInCombat(),
                        run.Carry.Opening.count(BotCarryOrders::IntoOf(run, pull)) != 0,
                        !pull->IsDungeonBoss() && BotBoonOrders::OnErrand(controller, run, member)))))
            continue;

        // The walk's question - a living bot member that stands somewhere. A member on the floor, a real
        // player (the human leash's subject) and a member whose navigation-link hop is in flight are not measured.
        if (walk)
        {
            if (!member->IsAlive() || IsRealPlayer(member))
                continue;
            if (BotCrossOrders::IsCrossing(member))
            {
                if (outCrossing)
                    ++*outCrossing;
                continue;
            }
            if (auto const stranded = gather.RegroupStranded.find(member->GetGUID());
                stranded != gather.RegroupStranded.end() && stranded->second.Stranded)
                continue;
            // A member channelling a gate's held use is rooted by it: the walk goes on and it catches up after.
            if (BotGateOrders::HeldAtUse(controller, run, member))
                continue;
        }

        // A member on the floor is *waited for*: the party does not open the next pack while one of
        // its own is recovering from corpse recovery. Without the wait the puller pulls into
        // a collapsing party and the corpse comes back inside the same pack and dies again. The wait is bounded by the recovery itself
        // (`BOT_DUNGEON_RECOVERY_HOLD_MS`): a corpse that is not coming back (recovery off, or a
        // member that cannot be revived) must not hold the run for good.
        if (!member->IsAlive())
        {
            std::map<ObjectGuid, uint32>::const_iterator const since = gather.RecoveringSinceMs.find(member->GetGUID());
            if (since != gather.RecoveringSinceMs.end()
                && getMSTimeDiff(since->second, now) < BOT_DUNGEON_RECOVERY_HOLD_MS)
            {
                outRecovering = true;
                outWorstName = member->GetName();
                // The distance goes with the name whoever is waited for: the
                // gather hold's give-up line has to name the straggler *and* say how far
                // back it is, and a corpse waiting to be raised is a straggler
                // too.
                outWorstDistance = std::max(outWorstDistance, bot->GetDistance(member));
                continue;
            }
        }

        float const distance = bot->GetDistance(member);
        // Inside the radius is not enough - a member behind a wall or round a corner cannot heal or
        // help the tank the moment it opens. A dead member past its recovery hold is not waited for at all.
        // The walk and the pull ask one sight question: a member inside the radius counts as gathered only when it stands
        // beside the puller or its eyes and the puller's meet (`BotSteer::UnitsEyesMeet`: two-way, eye height, M2s ignored - the follower's own
        // stop test and spell line of sight). A follower held for sight re-picks a stop that sees the anchor every
        // `BOT_STOP_TEST_MS`, so the hold releases; sight is required both to start and to release the hold. The
        // core's `IsWithinLOSInMap` default is one way and M2-blocked: where it sees a member inside the
        // radius whose eyes do not meet the puller's the run says so once per relog (`Group.lead.sight`).
        // The eyes are measured only where the answer turns on them: a member out of every radius below is not gathered either way.
        std::optional<bool> seen;
        auto const sight = [&]()
        {
            if (!seen)
                seen = !member->IsAlive() || eyesMeet(member);
            return *seen;
        };
        if (member->IsAlive())
        {
            if (distance <= radius && (!gather.SightLogMs || getMSTimeDiff(gather.SightLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS) && !sight())
            {
                bool const core = member->IsWithinLOSInMap(bot);
                if (core)
                {
                    gather.SightLogMs = now ? now : 1;
                    RunRow("lead", "sight", bot, run.Group, run.InstanceId).Str("member", member->GetName())
                        .Bool("core_los", core).Bool("eyes_meet", sight()).Real("yd", distance)
                        .Real("x", member->GetPositionX()).Real("y", member->GetPositionY()).Real("z", member->GetPositionZ())
                        .Real("tank_x", bot->GetPositionX()).Real("tank_y", bot->GetPositionY()).Real("tank_z", bot->GetPositionZ())
                        .Real("eye_z", BotSteer::EyeZ(member->GetMap(), member->GetPhaseShift(), member->GetPositionX(),
                            member->GetPositionY(), member->GetPositionZ(), member->GetCollisionHeight()))
                        .Real("tank_eye_z", BotSteer::EyeZ(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(),
                            bot->GetPositionY(), bot->GetPositionZ(), bot->GetCollisionHeight()))
                        .Emit();
                }
            }
        }
        bool near = BotDungeonPrepRules::WithPuller(distance, radius, distance <= radius && sight());
        // A member standing on its arrived follow stop is as close as the follow layer puts it: a running walk hold's
        // tighter release radius does not apply to it, the full gather radius does.
        if (!near && radiusOverride > 0.0f && member->IsAlive() && distance <= fullRadius && sight())
            if (BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI()))
                near = ai->StandsOnFollowStop(bot->GetGUID(), now);
        if (!near && walk && member->IsAlive())
            if (BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI()))
                near = BotDungeonPrepRules::WalksFromGround(ai->WaitsAtGround(now), distance <= BotDungeonPrepRules::FROM_GROUND_YARDS && sight(), distance);
        if (!near && member->IsAlive() && !IsRealPlayer(member))
            near = BotDungeonPrepRules::FinishesLeftover(!run.Pull.Leftover.empty(), !sBotRotationMgr->IsPartyHealer(member), member->IsInCombat(),
                FightsBesidesLeftover(run, member), distance);
        if (near)
            ++outNear;
        else if (std::max(distance, 0.1f) > outWorstDistance)
        {
            outWorstDistance = std::max(distance, 0.1f);
            outWorstName = member->GetName();
            if (outBlind && outBlind->empty() && !sight())
                *outBlind = member->GetName();
            if (outWorst)
                *outWorst = member;
        }
    }

    return !outRecovering && outWorstDistance <= 0.0f;
}

void BotPrepOrders::MeasureGather(Player* bot, Run const& run, float& outWorstYd, std::string& outWorstName,
    bool& outAllSight, uint32& outLiving)
{
    outWorstYd = 0.0f;
    outWorstName.clear();
    outAllSight = true;
    outLiving = 1;

    Group* const group = bot->GetGroup();
    if (!group)
        return;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;

        ++outLiving;
        float const distance = bot->GetDistance(member);
        if (distance > outWorstYd)
        {
            outWorstYd = distance;
            outWorstName = member->GetName();
        }
        if (!BotSteer::UnitsEyesMeet(bot, member))
            outAllSight = false;
    }
}

BotPrepOrders::Decision BotPrepOrders::PartyHolds(BotInstanceController& controller, Player* bot, Run& run, uint32 now,
    bool beforeWalk, bool movementOverridden, bool engaged, Creature const* pull)
{
    GatherState& gather = PartyOf(controller, run).Gather;

    // --- the party's real player, whenever the run has one --
    //
    // A *real player* is her own subject, because she is a person and not a bot
    // with a route: she has to be close enough to *follow* (the user's own 15 yd),
    // the run calls her back in party chat while it waits, and it waits far longer
    // than it would for a bot before it gives up. "In the run" is the same
    // question `PickNextPack` asks for its own search centre - a member of this
    // group, in the world, on this run's map - and the same predicate
    // `BotAI::ResolveFollowTarget` uses to find the person the party walks behind.
    // A *bot* is never measured here: it is the rule at the bottom.
    float const leashYards = std::max(0.0f, sBotConfig->Dungeon.HumanLeashYards);

    Player* human = nullptr;
    float humanYards = 0.0f;
    if (leashYards > 0.0f)
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsInWorld() || member->GetMapId() != run.MapId)
                    continue;
                if (!IsRealPlayer(member))
                    continue;

                float const yards = bot->GetDistance(member);
                if (!human || yards > humanYards)
                {
                    human = member;
                    humanYards = yards;
                }
            }

    // --- the entry settle --------------------------------
    //
    // The run has just landed, and the one thing it may *not* do is walk: a party
    // that marches out of the landing pocket while its last members are still
    // loading in pulls a large fight at the door. So the phase holds the walk and the pull -
    // and with them the tank's own engage - until every live member of the run is
    // on the map and awake. A member who is *attacked* still fights back: this
    // gates starting a fight, not defending in one, which is why the assist and
    // the rotation are left alone.
    bool settleEnded = false;
    if (run.Entry)
    {
        EntrySettle settle;
        MeasureEntrySettle(bot, run, gather, settle);

        if (settle.Ready)
        {
            settleEnded = true;
            EndHold(controller, bot, HOLD_ENTRY, false, now);
            run.Entry = false;
            gather.EntrySeen.clear();
            gather.EntryLogMs = 0;

            RunRow("run", "sync", bot, run.Group, run.InstanceId, "framework").Str("result", "over").UInt("landed", settle.Landed)
                .UInt("members", settle.Members).Str("human", settle.Human ? settle.Human->GetName() : std::string())
                .Real("human_moved_yd", settle.HumanMovedYards).Emit();
        }
        else if (settle.HumanSleeping && settle.Human)
        {
            // The one member a session cannot vouch for is the person: whether she
            // is *there* is only visible in her position. Her case is the leash's
            // own machinery - the calls, the wait, the announcement, the grace -
            // and never the settle's safety net, which exists for a member that
            // never arrived and would name her as one.
            return HoldHumanLeash(controller, bot, run, now, settle.Human, settle.HumanYards,
                "the run has landed and she has not moved from her landing point yet", movementOverridden);
        }
        else
        {
            // A member that has not landed, or is still on the way in. The settle
            // holds *silently* (there is nothing to say to someone whose client is
            // still loading) and is bounded by its own safety net, so a transfer
            // that never completes cannot hold the run at the door for ever.
            uint32 const settleMs = uint32(std::max(0, sBotConfig->Dungeon.EntrySettleTimeoutSeconds)) * 1000u;

            if (settleMs && gather.EntrySinceMs && getMSTimeDiff(gather.EntrySinceMs, now) >= settleMs)
            {
                settleEnded = true;
                EndHold(controller, bot, HOLD_ENTRY, true, now);
                run.Entry = false;
                gather.EntrySeen.clear();
                gather.EntryLogMs = 0;

                RunRow("run", "sync", bot, run.Group, run.InstanceId, "framework").Str("result", "safety_net")
                    .Real("seconds", getMSTimeDiff(gather.EntrySinceMs, now) / 1000.0).Str("waiting", settle.Waiting)
                    .UInt("landed", settle.Landed).UInt("members", settle.Members).UInt("timeout_s", settleMs / 1000).Emit();
            }
            else
            {
                GiveHold(controller, bot, run, HOLD_ENTRY, now);
                BotPullerOrders::HoldAnchor(bot, movementOverridden);

                if (!gather.EntryLogMs || getMSTimeDiff(gather.EntryLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS)
                {
                    gather.EntryLogMs = now;
                    RunRow("run", "sync", bot, run.Group, run.InstanceId, "framework").Str("result", "holding")
                        .Str("waiting", settle.Waiting).UInt("landed", settle.Landed).UInt("members", settle.Members)
                        .UInt("timeout_s", settleMs / 1000).Emit();
                }

                return Decision::Hold;
            }
        }
    }

    // The settle ended on this tick. The first-gather holds (`BotPrepOrders::FirstGatherHolds`) stand down while the
    // settle runs and were asked before it ended, so the walk and the pull wait for the next tick, where they are
    // asked: otherwise the puller walks off the gather before the placers put down their objects and the members
    // take from them.
    if (settleEnded && !engaged && !bot->IsInCombat())
    {
        BotPullerOrders::HoldAnchor(bot, movementOverridden);
        return Decision::Hold;
    }

    // --- the human leash by distance ---------------------
    if (human && humanYards > leashYards)
        return HoldHumanLeash(controller, bot, run, now, human, humanYards,
            Trinity::StringFormat("'{}' is {:.0f} yd behind the puller, past Bot.Dungeon.HumanLeashYards = {:.0f}",
                human->GetName(), humanYards, leashYards),
            movementOverridden);

    // Neither shape of the leash holds any more: the run resumes exactly as it was
    // before the leash existed, and an announcement already made is *void*
    // (nothing further is said and nobody leaves).
    if (gather.LeashHoldSinceMs)
        // The suspension's other end, and the same one-line-per-transition
        // throttle as its start: the follow layer's anchor is hers again from this
        // tick on, which every member's own `UpdateInstanceParty` line then shows
        // as "following '<name>'". \a human is named when she is still around to
        // be walked behind - a leash that ends because she left the group or the
        // map has nobody to name.
        RunRow("lead", "anchor", bot, run.Group, run.InstanceId).Str("result", "released")
            .Str("human", human ? human->GetName() : std::string())
            .Bool("follow_enabled", sBotConfig->Follow.Enabled).Emit();

    ResetHumanLeash(controller, bot, gather, now);

    // Out of combat the walk waits for the party too - every living bot member within
    // `Bot.Dungeon.PartyGatherRadius` of the anchor, a member mid-crossing a navigation link left out (its hop
    // lands it at the far mouth, where the anchor that crossed first stands held). The anchor in a fight (a
    // member escaping a hazard is the fight's, not the walk's) or mid-hop itself (a hold would cut the hop's
    // spline) walks as before.
    if (beforeWalk && (bot->IsInCombat() || BotCrossOrders::IsCrossing(bot)))
        return Decision::Advance;

    // The engaged pick is a fight already on - the creatures are hitting the party - so the gather
    // hold does not keep the tank standing in it. Nor does it for a pull brought to the fight the party is in: its members
    // stand where they fight.
    if (engaged || run.Pull.OverlapPull)
    {
        gather.PullGather.SinceMs = 0;
        return Decision::Advance;
    }

    return GatherHolds(controller, bot, run, beforeWalk ? Gather::Walk : Gather::Pull, now, movementOverridden, pull);
}

bool BotPrepOrders::FarBehindSpent(BotInstanceController& controller, Player* anchor, Run const& run, uint32 now, char const* hold)
{
    GatherState& gather = PartyOf(controller, run).Gather;
    uint32 const boundMs = uint32(std::max(0, sBotConfig->Dungeon.GatherTimeoutSeconds)) * 1000u;
    Group* const group = anchor->GetGroup();
    if (!group || !boundMs)
        return false;
    bool spent = false;
    float const radius = GatherRadiusFor(anchor);
    // The members the next pull would miss: far behind, or dead. A passage needs every member at the one that opens it.
    uint32 farMembers = std::string_view(hold) == "passage" ? 2 : 0;
    for (GroupReference const& reference : group->GetMembers())
        if (Player const* const member = reference.GetSource(); member && member != anchor && (!member->IsAlive() || !member->IsInWorld()
            || member->GetMap() != anchor->GetMap() || anchor->GetExactDist(member) > radius))
            ++farMembers;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == anchor)
            continue;
        float const yd = member->IsInWorld() && member->GetMap() == anchor->GetMap() ? anchor->GetExactDist(member) : 0.0f;
        auto const known = gather.Far.find(member->GetGUID());
        if (!member->IsAlive() || IsRealPlayer(member) || yd <= radius || run.Gates.Away.count(member->GetGUID()))
        {
            if (known != gather.Far.end())
                gather.Far.erase(known);
            continue;
        }
        if (known == gather.Far.end() && yd <= BotDungeonPrepRules::FAR_BEHIND_YD)
            continue;
        FarWait& far = gather.Far[member->GetGUID()];
        // Only the time the party waits counts: a gap between two holds is the party's own walk.
        if (far.AskedMs)
            far.HeldMs += std::min(getMSTimeDiff(far.AskedMs, now), BOT_DUNGEON_FAR_TICK_MS);
        far.AskedMs = now ? now : 1;
        if (member->IsInCombat() || member->IsBeingTeleported() || BotCrossOrders::IsCrossing(member))
            continue;
        if (!far.JudgedMs || getMSTimeDiff(far.JudgedMs, now) >= BOT_DUNGEON_REGROUP_PROBE_MS)
        {
            far.JudgedMs = now ? now : 1;
            float const overYd = BotCrossOrders::YardsOverLink(member, anchor);
            far.NeedsLink = overYd >= 0.0f || BotCrossOrders::NeedsLink(member, anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ());
            far.ComesMs = uint32((overYd >= 0.0f ? overYd : yd) / std::max(1.0f, member->GetSpeed(MOVE_RUN)) * 1000.0f);
        }
        bool const without = !group->isRaidGroup() && BotDungeonPrepRules::PullsWithout(!sBotRotationMgr->IsPartyHealer(member), farMembers,
            far.NeedsLink, far.ComesMs);
        if (!without && !BotDungeonPrepRules::FarWaitSpent(far.HeldMs, boundMs))
            continue;
        spent = true;
        if (!far.Told)
        {
            far.Told = true;
            RunRow("lead", "regroup", anchor, run.Group, run.InstanceId).Str("result", "far_behind").Str("hold", hold).Str("straggler", member->GetName())
                .Real("straggler_yd", yd).Bool("needs_link", far.NeedsLink).Real("comes_s", far.ComesMs / 1000.0).Real("held_s", far.HeldMs / 1000.0).Bool("without", without).Emit();
        }
    }
    return spent;
}

BotPrepOrders::Decision BotPrepOrders::GatherHolds(BotInstanceController& controller, Player* bot, Run& run, Gather question, uint32 now,
    bool movementOverridden, Creature const* pull)
{
    GatherState& gather = PartyOf(controller, run).Gather;
    bool const beforeWalk = question != Gather::Pull;
    bool const linkHold = question == Gather::UseLink;
    char const* const holdName = linkHold ? HOLD_USE_LINK : beforeWalk ? HOLD_WALK : HOLD_PULL;
    GatherClock& clock = linkHold ? gather.LinkGather : beforeWalk ? gather.WalkGather : gather.PullGather;

    // A hold the run stopped asking (it walked on, fought, left the question) is over; the next ask is a new one.
    if (clock.AskedMs && BotDungeonPrepRules::HoldLapsed(clock.SinceMs != 0, getMSTimeDiff(clock.AskedMs, now), BOT_DUNGEON_GATHER_HOLD_GAP_MS))
    {
        clock.SinceMs = 0;
        clock.TimedOut = false;
    }
    clock.AskedMs = now ? now : 1;

    // --- the gather hold: a *bot* straggler (or nobody at all) ------
    std::string worstName;
    float worstDistance = 0.0f;
    uint32 near = 0, members = 0;
    bool recovering = false;
    std::string blind;
    uint32 crossing = 0;
    Player* worst = nullptr;

    // The walk does not wait for a member that cannot walk to the anchor: a living bot member out of combat, beyond the
    // gather radius, not mid-hop, holding no nav-link approach, whose own path to the anchor does not reach it (probed
    // once per BOT_DUNGEON_REGROUP_PROBE_MS). `PartyGathered` leaves it out of the walk's question; the follow layer's
    // bounded teleport (`BotAI::UpdateFollowStall`, the cut hold) brings it.
    if (beforeWalk && !bot->IsInCombat())
    {
        float const strandRadius = GatherRadiusFor(bot);
        std::set<ObjectGuid> probed;
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsInWorld() || member->GetMap() != bot->GetMap() || !member->IsAlive()
                    || IsRealPlayer(member) || member->IsInCombat() || member->IsBeingTeleported() || BotCrossOrders::IsCrossing(member)
                    || bot->GetExactDist(member) <= strandRadius)
                    continue;
                probed.insert(member->GetGUID());
                RegroupProbe& probe = gather.RegroupStranded[member->GetGUID()];
                if (probe.Ms && getMSTimeDiff(probe.Ms, now) < BOT_DUNGEON_REGROUP_PROBE_MS)
                    continue;
                probe.Ms = now ? now : 1;
                bool const approach = BotCrossOrders::IsApproaching(member);
                bool stranded = false;
                if (!approach)
                {
                    PathGenerator own(member);
                    own.CalculatePath(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), false);
                    PathType const ownType = own.GetPathType();
                    G3D::Vector3 const ownEnd = own.GetActualEndPosition();
                    stranded = (ownType & PATHFIND_NOPATH) || ((ownType & PATHFIND_INCOMPLETE)
                        && own.GetPolyLength() < MAX_PATH_LENGTH && bot->GetExactDist(ownEnd.x, ownEnd.y, ownEnd.z) > strandRadius);
                    if (stranded && !probe.Stranded)
                        RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("state", "walk_past").Str("hold", holdName)
                            .Str("member", member->GetName()).Real("yd", bot->GetExactDist(member))
                            .UInt("path_type", uint32(ownType)).UInt("polys", own.GetPolyLength())
                            .Real("x", member->GetPositionX()).Real("y", member->GetPositionY()).Real("z", member->GetPositionZ())
                            .Emit();
                }
                probe.Stranded = stranded;
            }
        for (auto it = gather.RegroupStranded.begin(); it != gather.RegroupStranded.end();)
            it = probed.count(it->first) ? std::next(it) : gather.RegroupStranded.erase(it);
    }
    else
        gather.RegroupStranded.clear();

    // A walk hold already running releases at the tighter radius (BOT_DUNGEON_WALK_RELEASE_FRACTION); a member standing
    // on its arrived follow stop releases at the full gather radius (`PartyGathered`).
    float const releaseRadius = beforeWalk && clock.SinceMs
        ? GatherRadiusFor(bot) * BOT_DUNGEON_WALK_RELEASE_FRACTION
        : 0.0f;
    bool gathered = PartyGathered(controller, bot, run, gather, worstName, worstDistance, near, members, recovering, &blind, beforeWalk, &crossing,
        &worst,
        releaseRadius, pull);
    // A boss and a nav link are gone to together.
    if (!gathered && !recovering && worst && worst->IsAlive() && !IsRealPlayer(worst) && (question == Gather::Walk || (pull && !IsEncounterBoss(pull)))
        && BotDungeonPrepRules::GoesOnAhead(run.PullRoute.KeyLevel != 0, worstDistance, beforeWalk ? -1.0f : bot->GetExactDist2d(pull)))
        gathered = true;
    // A member whose hop is in flight lands at the link's far mouth: the walk waits there for it (the anchor that
    // crossed first stands at that mouth) instead of walking on while it is in the air - the same hold and bound.
    bool const waitCrossing = beforeWalk && gathered && crossing;
    if (gathered && !waitCrossing)
    {
        if (clock.SinceMs)
            EndHold(controller, bot, holdName, false, now);
        clock.SinceMs = 0;
        clock.TimedOut = false;
        gather.RegroupGain.clear();
        if (!beforeWalk)
            gather.Far.clear();
        return Decision::Advance;
    }

    float const gatherRadius = GatherRadiusFor(bot);

    // A member that cannot come is recovered instead of waited for: a living bot member out of combat, beyond the
    // gather radius, not mid-hop, holding no nav-link approach and not being teleported, whose distance to the anchor has
    // not fallen by BOT_DUNGEON_REGROUP_GAIN_YD within BOT_DUNGEON_REGROUP_STUCK_MS and whose own path to the anchor does
    // not reach it gets the follow layer's bounded teleport to the anchor. So does, at once, one whose walks all end where it
    // stands (`BotAI::FollowWalksFail`) and that keeps a running hold from releasing. A member that walks toward the anchor gains
    // every second and is waited for.
    if (!bot->IsInCombat())
        if (Group* const group = bot->GetGroup())
        {
            std::set<ObjectGuid> seen;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsInWorld() || member->GetMap() != bot->GetMap() || !member->IsAlive()
                    || IsRealPlayer(member) || member->IsInCombat() || member->IsBeingTeleported() || BotCrossOrders::IsCrossing(member))
                    continue;
                float const yd = bot->GetExactDist(member);
                BotAI* const ai = dynamic_cast<BotAI*>(member->GetAI());
                bool const walksFail = ai && ai->FollowWalksFail();
                if (yd <= gatherRadius && !(releaseRadius > 0.0f && yd > releaseRadius && walksFail))
                    continue;
                seen.insert(member->GetGUID());
                LinkHoldGain& g = gather.RegroupGain[member->GetGUID()];
                if (!g.BestMs || yd < g.BestYd - BOT_DUNGEON_REGROUP_GAIN_YD)
                {
                    g.BestYd = yd;
                    g.BestMs = now ? now : 1;
                    continue;
                }
                if (!walksFail && getMSTimeDiff(g.BestMs, now) < BOT_DUNGEON_REGROUP_STUCK_MS)
                    continue;
                if (BotCrossOrders::IsApproaching(member))
                    continue;
                PathGenerator own(member);
                own.CalculatePath(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), false);
                PathType const ownType = own.GetPathType();
                G3D::Vector3 const ownEnd = own.GetActualEndPosition();
                bool const noWalk = walksFail || (ownType & PATHFIND_NOPATH) || ((ownType & PATHFIND_INCOMPLETE)
                    && own.GetPolyLength() < MAX_PATH_LENGTH && bot->GetExactDist(ownEnd.x, ownEnd.y, ownEnd.z) > gatherRadius);
                if (!noWalk)
                {
                    g.BestMs = now ? now : 1;   // asked again after another BOT_DUNGEON_REGROUP_STUCK_MS
                    continue;
                }
                g.BestMs = 0;
                if (ai)
                    ai->RegroupUnstick(bot, getMSTimeDiff(clock.SinceMs ? clock.SinceMs : now, now), holdName);
            }
            for (auto it = gather.RegroupGain.begin(); it != gather.RegroupGain.end();)
                it = seen.count(it->first) ? std::next(it) : gather.RegroupGain.erase(it);
        }

    // The hold is *bounded*: an unbounded hold stalls the run for good
    // when a member is frozen by the questing layer. The
    // bound does not make the party gather: when it is spent the pull opens
    // *without* the straggler, and the follower assist re-acquires whoever
    // catches up (a member that closes on the puller is already walked to it
    // by `BotAI::FollowPartyAnchor` and joins the fight like any other).
    // While an instance hazard with shelters runs, the walk between shelters fits in the calm: each shelter seek ends
    // the hold and the next calm starts a new one, so the walk hold's bound is shorter than the calm.
    constexpr uint32 SHELTER_WALK_GATHER_TIMEOUT_MS = 10000;
    uint32 const gatherTimeoutMs = BotDungeonPrepRules::GatherBoundMs(
        uint32(std::max(0, sBotConfig->Dungeon.GatherTimeoutSeconds)) * 1000u, beforeWalk && BotShelterOrders::Active(bot),
        SHELTER_WALK_GATHER_TIMEOUT_MS);

    if (!clock.SinceMs)
    {
        clock.SinceMs = now ? now : 1;
        if (linkHold)
        {
            gather.LinkHoldBest.clear();
            gather.LinkHoldExtended = false;
        }
    }

    bool expired = gatherTimeoutMs && getMSTimeDiff(clock.SinceMs, now) >= gatherTimeoutMs;
    // One member far behind is waited for within one bound, whichever hold asks: the next hold does not begin it again.
    if (!linkHold && !waitCrossing && FarBehindSpent(controller, bot, run, now, holdName))
        expired = expired || !worst || gather.Far.count(worst->GetGUID());

    // The `use` link hold waits past its bound for a member still walking to the anchor (a nav-link approach
    // to the mouth the anchor stands in, or ground gained recently), up to BOT_DUNGEON_USE_LINK_HOLD_MAX_MS.
    uint32 approaching = 0, gaining = 0;
    std::string walkerName;
    float walkerYd = 0.0f;
    if (linkHold)
    {
        float const radius = GatherRadiusFor(bot);
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive()
                    || IsRealPlayer(member))
                    continue;
                float const yd = bot->GetExactDist(member);
                if (yd <= radius)
                    continue;
                LinkHoldGain& g = gather.LinkHoldBest[member->GetGUID()];
                if (!g.BestMs || yd < g.BestYd - BOT_DUNGEON_USE_LINK_GAIN_YD)
                {
                    g.BestYd = yd;
                    g.BestMs = now ? now : 1;
                }
                // A member walking a corridor that winds away from the anchor first (the Den's south valley) moves
                // without gaining: BOT_DUNGEON_USE_LINK_MOVE_YD from where it stood counts as walking too.
                if (!g.MovedMs || member->GetExactDist(g.X, g.Y, g.Z) > BOT_DUNGEON_USE_LINK_MOVE_YD)
                {
                    g.X = member->GetPositionX();
                    g.Y = member->GetPositionY();
                    g.Z = member->GetPositionZ();
                    g.MovedMs = now ? now : 1;
                    g.BestMs = g.MovedMs;
                }
                bool walking = false;
                if (BotCrossOrders::ApproachesMouthOf(member, bot))
                {
                    ++approaching;
                    walking = true;
                }
                else if (getMSTimeDiff(g.BestMs, now) < BOT_DUNGEON_USE_LINK_GAIN_MS)
                {
                    ++gaining;
                    walking = true;
                }
                if (walking && yd > walkerYd)
                {
                    walkerYd = yd;
                    walkerName = member->GetName();
                }
            }
        if (expired && BotDungeonPrepRules::LinkHoldExtends(approaching + gaining, getMSTimeDiff(clock.SinceMs, now), BOT_DUNGEON_USE_LINK_HOLD_MAX_MS))
        {
            expired = false;
            if (!gather.LinkHoldExtended)
            {
                gather.LinkHoldExtended = true;
                RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "extended").Str("hold", holdName)
                    .UInt("approaching", approaching).UInt("gaining", gaining).Str("walker", walkerName).Real("walker_yd", walkerYd)
                    .Real("held_s", getMSTimeDiff(clock.SinceMs, now) / 1000.0).UInt("max_s", BOT_DUNGEON_USE_LINK_HOLD_MAX_MS / 1000).Emit();
            }
        }
    }

    if (!expired)
    {
        GiveHold(controller, bot, run, holdName, now);
        if (beforeWalk)
        {
            // The walk stands where it is while the party closes up: a point move still in flight is stopped, and
            // the walk's give-up clocks (the guide step's, the route anchor's) are the party's regroup, not a
            // stall - the hold's own bound is shorter than either.
            BotPullerOrders::HoldAnchor(bot, movementOverridden);
            run.Walk.GuideProgressMs = now;
            if (run.Route.RouteProgressMs)
                run.Route.RouteProgressMs = now ? now : 1;
        }

        if (!gather.WaitLogMs || getMSTimeDiff(gather.WaitLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS)
        {
            gather.WaitLogMs = now;
            std::string const why = waitCrossing
                ? Trinity::StringFormat("{} member(s) mid-crossing a navigation link", crossing)
                : recovering
                ? Trinity::StringFormat("'{}' is recovering from corpse recovery, {:.0f} yd back", worstName, worstDistance)
                : blind == worstName
                ? Trinity::StringFormat("'{}' is {:.0f} yd back, out of line of sight", worstName, worstDistance)
                : Trinity::StringFormat("'{}' is {:.0f} yd back", worstName, worstDistance);
            BotEvent row = RunRow("lead", "regroup", bot, run.Group, run.InstanceId);
            row.Str("result", "holding").Str("hold", holdName)
                .UInt("near", near).UInt("members", members).UInt("crossing", crossing).Real("radius", gatherRadius).Str("why", why)
                .UInt("timeout_s", gatherTimeoutMs / 1000);
            if (linkHold)
                row.UInt("approaching", approaching).UInt("gaining", gaining).Real("held_s", getMSTimeDiff(clock.SinceMs, now) / 1000.0);
            // What the straggler is doing while it is waited for - its movement generator, whether its
            // spline has ended (standing), its fight - so a hold that does not end says why from its own row.
            if (worst && worst->IsInWorld())
                row.UInt("straggler_motion", uint32(worst->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE)))
                    .Bool("straggler_standing", worst->movespline->Finalized()).Bool("straggler_in_combat", worst->IsInCombat())
                    .Real("straggler_x", worst->GetPositionX()).Real("straggler_y", worst->GetPositionY())
                    .Real("straggler_z", worst->GetPositionZ());
            row.Emit();
        }

        return Decision::Hold;
    }

    // The bound is spent: say so once, naming the straggler and its distance,
    // and let the caller open the pull.
    if (!clock.TimedOut)
    {
        clock.TimedOut = true;
        EndHold(controller, bot, holdName, true, now);
        RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "gave_up").Str("hold", holdName)
            .UInt("near", near).UInt("members", members).Real("radius", gatherRadius).Str("straggler", worstName)
            .Real("straggler_yd", worstDistance).Bool("straggler_sight", blind != worstName)
            .UInt("timeout_s", gatherTimeoutMs / 1000).UInt("approaching", approaching).UInt("gaining", gaining)
            .Real("held_s", getMSTimeDiff(clock.SinceMs, now) / 1000.0).Emit();
    }

    return Decision::Advance;
}

void BotPrepOrders::ResetHumanLeash(BotInstanceController& controller, Player* tank, GatherState& gather, uint32 now)
{
    if (gather.LeashHoldSinceMs)
        EndHold(controller, tank, HOLD_LEASH, false, now);
    gather.LeashHoldSinceMs = 0;
    gather.LeashCallMs = 0;
    gather.LeashCallToggle = 0;
    gather.LeashAnnounced = false;
    gather.LeashGraceMs = 0;
    gather.LeashGraceX = 0.0f;
    gather.LeashGraceY = 0.0f;
}

BotPrepOrders::Decision BotPrepOrders::HoldHumanLeash(BotInstanceController& controller, Player* bot, Run& run, uint32 now,
    Player* human, float distance, std::string const& reason, bool movementOverridden)
{
    GatherState& gather = PartyOf(controller, run).Gather;
    GiveHold(controller, bot, run, HOLD_LEASH, now);
    uint32 const waitMs = uint32(std::max(0, sBotConfig->Dungeon.HumanLeashWaitSeconds)) * 1000u;
    uint32 const graceMs = uint32(std::max(0, sBotConfig->Dungeon.HumanLeashGraceSeconds)) * 1000u;
    uint32 const callMs = uint32(std::max(0, sBotConfig->Dungeon.HumanLeashCallSeconds)) * 1000u;

    if (!gather.LeashHoldSinceMs)
    {
        gather.LeashHoldSinceMs = now;
        gather.LeashCallMs = now;            // the first line goes out one interval later
        gather.LeashCallToggle = 0;          // ... and it is the "Follow me, <name>" one
        gather.LeashAnnounced = false;
        gather.LeashGraceMs = 0;
        gather.LeashGraceX = 0.0f;
        gather.LeashGraceY = 0.0f;

        // The hold and the follow layer's suspension are the same moment, so this
        // is where the suspension is said out loud (once per hold, the state's own
        // transition): `BotAI::ResolveFollowTarget` withholds the party's real
        // player as the anchor for exactly as long as `LeashHoldSinceMs` is set.
        // The layer is named with the value the process is actually running, so a
        // log read later says whether there was anything to suspend.
        RunRow("lead", "anchor", bot, run.Group, run.InstanceId).Str("result", "suspended").Str("human", human->GetName())
            .Bool("follow_enabled", sBotConfig->Follow.Enabled).Emit();
    }

    // The guide's own clocks are a bound on a walk that gets *nowhere*, and a hold
    // is not a failed walk: while the party stands still for its player the step
    // it is on keeps its whole budget, instead of being given up - and stepped
    // over - by the 60 s watchdog mid-leash. It is the same reset the recovery
    // lane (`BotRecoveryOrders`) makes for the same reason.
    run.Walk.GuideStepMs = now;
    run.Walk.GuideProgressMs = now;
    run.Walk.GuideBestDistance = 0.0f;
    run.Walk.GuideInPlaceMs = 0;

    // The anchor does not advance. `WalkToGuideStep` re-issues the puller's point
    // motion every tick, so returning before it only stops the *next* one - the
    // one already in flight is stopped here.
    BotPullerOrders::HoldAnchor(bot, movementOverridden);

    // The calls, throttled to one line per interval and only until the
    // announcement: after it the run has said its last word, and a further
    // "Follow me" would argue with it. The first line goes out one *interval*
    // after the hold begins (`LeashCallMs` starts at the hold's own clock), so a
    // player who moves promptly - the entry settle's own case, or a step aside to
    // loot - never hears a call at all.
    if (!gather.LeashAnnounced && callMs && (!gather.LeashCallMs || getMSTimeDiff(gather.LeashCallMs, now) >= callMs))
    {
        gather.LeashCallMs = now;

        std::string const text = gather.LeashCallToggle
            ? Trinity::StringFormat("This way, {}", human->GetName())
            : Trinity::StringFormat("Follow me, {}", human->GetName());
        gather.LeashCallToggle ^= 1;

        LeashChat(bot->GetGroup(), bot,
            Trinity::StringFormat("calling her back - {}", reason),
            text);
    }

    // The leash's own end. The wait is *before* the announcement - nothing is
    // given up at this point, the run is still standing there with everything it
    // had - and the announcement buys the player one more interval, the grace, in
    // which a *move* is the whole answer (the user's trigger: one step is
    // enough). 0 waits for ever: no announcement, no departure.
    float const dx = human->GetPositionX() - gather.LeashGraceX;
    float const dy = human->GetPositionY() - gather.LeashGraceY;
    bool const moved = dx * dx + dy * dy > BOT_DUNGEON_HUMAN_LEASH_MOVE_YARDS * BOT_DUNGEON_HUMAN_LEASH_MOVE_YARDS;
    switch (BotDungeonPrepRules::LeashStepOf(waitMs, getMSTimeDiff(gather.LeashHoldSinceMs, now), gather.LeashAnnounced, moved,
        graceMs, gather.LeashGraceMs ? getMSTimeDiff(gather.LeashGraceMs, now) : 0))
    {
        case LeashStep::Hold:
            break;
        case LeashStep::Announce:
            gather.LeashAnnounced = true;
            gather.LeashGraceMs = now;
            gather.LeashGraceX = human->GetPositionX();
            gather.LeashGraceY = human->GetPositionY();

            // Both facts the user asked for, in the party's own chat: the player
            // is named as away *and* the run as giving up - and it is said before
            // anything is left.
            LeashChat(bot->GetGroup(), bot,
                Trinity::StringFormat("giving up after {:.0f} s of holding ({}) - her grace of Bot.Dungeon.HumanLeashGraceSeconds = {} s starts now",
                    getMSTimeDiff(gather.LeashHoldSinceMs, now) / 1000.0f, reason, graceMs / 1000),
                Trinity::StringFormat("{} appears to be away - I am giving up and leaving the dungeon.", human->GetName()));

            break;
        // The grace, and it is movement-gated: the only question is whether the
        // player has *moved* from where she stood when the announcement was made.
        // One step voids the give-up (a person answering is not an absent one,
        // whatever her distance) and puts the run back into the wait it was in -
        // a fresh, full one, because the run's patience is not a punishment. A
        // grace that passes with her exactly where she was is the absent player
        // the announcement named, and the run leaves.
        case LeashStep::Void:
            RunRow("lead", "leash", bot, run.Group, run.InstanceId).Str("result", "void").Str("human", human->GetName())
                .Real("moved_yd", std::sqrt(dx * dx + dy * dy)).UInt("wait_s", waitMs / 1000).Emit();

            gather.LeashHoldSinceMs = now;
            gather.LeashCallMs = now;            // the calls resume with the hold
            gather.LeashCallToggle = 0;
            gather.LeashAnnounced = false;
            gather.LeashGraceMs = 0;
            gather.LeashGraceX = 0.0f;
            gather.LeashGraceY = 0.0f;
            break;
        case LeashStep::Leave:
            return LeaveOnHumanLeash(bot, run, gather, now, human, distance);
    }

    return Decision::Hold;
}

BotPrepOrders::Decision BotPrepOrders::LeaveOnHumanLeash(Player* bot, Run& run, GatherState const& gather, uint32 now,
    Player* human, float distance)
{
    float const leashYards = std::max(0.0f, sBotConfig->Dungeon.HumanLeashYards);
    uint32 const waitSeconds = uint32(std::max(0, sBotConfig->Dungeon.HumanLeashWaitSeconds));
    uint32 const graceSeconds = uint32(std::max(0, sBotConfig->Dungeon.HumanLeashGraceSeconds));

    Group* const group = bot->GetGroup();
    if (!group)
        return Decision::Advance;

    ObjectGuid const groupGuid = run.Group;
    uint32 const mapId = run.MapId;

    std::vector<ObjectGuid> present;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && member->IsInWorld() && member->GetMapId() == mapId)
            present.push_back(member->GetGUID());
    }

    if (present.empty())
        return Decision::Advance;

    std::string const why = Trinity::StringFormat(
        "the run stood down on its human leash: '{}' stayed more than Bot.Dungeon.HumanLeashYards = {:.0f} yd behind the puller (she was {:.0f} yd back when the grace ended) for {:.0f} s and did not move at all during the {:.0f} s grace that followed the announcement (Bot.Dungeon.HumanLeashWaitSeconds = {}, HumanLeashGraceSeconds = {})",
        human->GetName(), leashYards, distance, getMSTimeDiff(gather.LeashHoldSinceMs, now) / 1000.0f, float(graceSeconds), waitSeconds, graceSeconds);

    if (!run.End.EndWritten)
    {
        run.End.EndedBy = "human_leash";
        RunRow("lead", "leash", bot, run.Group, run.InstanceId).Str("result", "stood_down").Str("human", human->GetName())
            .Str("why", why).UInt("members", present.size()).Emit();
        BotCompletionOrders::WriteRunEnd(run, why, bot);
    }

    // The run's *existing* exit, taken exactly as the wipe bound (R8) and the
    // ending phase take it: the core's own roll-out out of the finder group. The
    // human is returned to her `joinPos` and the bots are sent out of the
    // instance and back onto their own routes (`BotLfgMgr::LeaveDungeonRun`).
    // `run` must not be touched after this call - a member's next tick may close
    // the run.
    sBotLfgMgr->QueueLeaveDungeonRun(groupGuid, present, why);
    return Decision::Left;
}

void BotPrepOrders::LeashChat(Group* group, Player* speaker, std::string const& what, std::string const& text)
{
    if (!group || !speaker || !speaker->GetSession() || text.empty())
        return;

    // The same broadcast `GuideChat` uses: the packet goes to the group's
    // sessions, a socket-less bot's own copy is dropped by
    // `WorldSession::SendPacket`, and the real player in the party reads it in
    // her chat frame. The log form is *deliberately* not the guide's: this is the
    // run calling its human, not a compiled-guide tip, and a log has to be able
    // to tell the two apart.
    WorldPackets::Chat::Chat packet;
    packet.Initialize(group->isRaidGroup() ? CHAT_MSG_RAID : CHAT_MSG_PARTY, LANG_UNIVERSAL, speaker, nullptr, text);
    group->BroadcastPacket(packet.Write(), false);

    RunRow("lead", "leash", speaker, group->GetGUID(), GroupInstanceIdOf(speaker)).Str("result", "chat").Str("what", what)
        .Str("speaker_role", GuideRoleName(GuideRoleIndex(speaker))).Str("text", text).Emit();
}

void BotPrepOrders::MeasureEntrySettle(Player* bot, Run const& run, GatherState& gather, EntrySettle& out)
{
    Group* const group = bot->GetGroup();
    if (!group)
    {
        out.Ready = true;
        return;
    }

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();

        // A member with no session is not in the run at all (a character that is
        // offline is not one the party can wait for, and it cannot be moved).
        if (!member || !member->GetSession())
            continue;

        ++out.Members;

        bool const real = IsRealPlayer(member);
        if (real && !out.Human)
            out.Human = member;

        // Landed: in the world, on this run's map, alive, and not still on the way
        // in. For a bot this *is* awake - its AI ticks from the moment its session
        // stands on the map - and no bot is asked to move: the party is supposed to
        // stand still, so a movement rule would trip the safety net on every
        // entry. That is exactly why the bound is a safety net and not the path.
        bool const here = member->IsInWorld() && member->GetMapId() == run.MapId;
        bool const transferring = member->IsBeingTeleported();
        if (!here || transferring || !member->IsAlive())
        {
            if (out.Waiting.empty())
                out.Waiting = Trinity::StringFormat("'{}' to {} on map {}", member->GetName(),
                    !here ? "land" : (transferring ? "finish its teleport" : "stand up (it is down)"),
                    run.MapId);
            continue;
        }

        ++out.Landed;

        if (!real)
            continue;

        // The party's player is *there* only once she has moved: the loading
        // screen is exactly what this waits out, and a client that has finished
        // loading is a client that posts its own position. Where she was first
        // seen on this map is the yardstick - the same movement floor the leash's
        // grace uses, so one predicate serves both.
        std::map<ObjectGuid, std::pair<float, float>>::iterator const seen = gather.EntrySeen.find(member->GetGUID());
        float moved = 0.0f;

        if (seen == gather.EntrySeen.end())
            gather.EntrySeen[member->GetGUID()] = std::make_pair(member->GetPositionX(), member->GetPositionY());
        else
        {
            float const dx = member->GetPositionX() - seen->second.first;
            float const dy = member->GetPositionY() - seen->second.second;
            moved = std::sqrt(dx * dx + dy * dy);
        }

        if (moved <= BOT_DUNGEON_HUMAN_LEASH_MOVE_YARDS)
        {
            out.HumanSleeping = true;
            out.HumanYards = bot->GetDistance(member);

            if (out.Waiting.empty())
                out.Waiting = Trinity::StringFormat("'{}' (the party's player) to move from her landing point", member->GetName());
            continue;
        }

        out.HumanYards = bot->GetDistance(member);
        if (moved > out.HumanMovedYards)
            out.HumanMovedYards = moved;
    }

    out.Ready = out.Waiting.empty();
}

void BotPrepOrders::LogCohesion(BotInstanceController& controller, Player* bot, Run const& run, uint32 now)
{
    if (run.Tank != bot->GetGUID())
        return;
    GatherState& gather = PartyOf(controller, run).Gather;

    // The row alone reads this shape: the walk and the pull ask for their own.
    if (now - gather.CohesionReadMs < BOT_DUNGEON_COHESION_READ_MS)
        return;
    gather.CohesionReadMs = now;

    // The anchor's own hop in flight puts it at the hop's position, not where it stands: the shape is
    // read again when it lands.
    if (BotCrossOrders::IsCrossing(bot))
        return;

    // The shape is the walk's question (`PartyGathered` \a walk: every living bot member not mid-crossing
    // within the radius and in line of sight), so a row reads exactly as the walk hold decides; `in_combat` (the anchor's) tells fight
    // spacing from the walk's, `crossing` the members whose hop is in flight.
    std::string worstName;
    float worstDistance = 0.0f;
    uint32 near = 0, members = 0;
    bool recovering = false;
    uint32 crossing = 0;
    std::string blind;
    bool const gathered = PartyGathered(controller, bot, run, gather, worstName, worstDistance, near, members, recovering, nullptr, /*walk=*/true, &crossing);

    float const radius = GatherRadiusFor(bot);

    // A strung-out party changes shape when the anchor's fight starts or ends (2 = strung out in a fight,
    // 0 = out of one), so an out-of-combat strung-out interval starts at a row of its own.
    bool const inCombat = bot->IsInCombat();
    int8 const state = gathered ? 1 : (inCombat ? 2 : 0);
    bool const transition = gather.Gathered != state;

    if (!transition && (gathered || now < gather.CohesionLogMs))
        return;

    gather.Gathered = state;
    gather.CohesionLogMs = now + BOT_DUNGEON_COHESION_RELOG_MS;

    // A row on the shape's change only (gathered <-> strung out); the relog clock is the text's.
    if (!transition)
        return;
    if (gathered)
        RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "gathered").UInt("near", near)
            .UInt("members", members).UInt("crossing", crossing).Real("radius", radius).Bool("pack_engaged", !run.Pack.empty())
            .Bool("in_combat", inCombat).Emit();
    else
    {
        // Who is out of sight is the row's alone.
        PartyGathered(controller, bot, run, gather, worstName, worstDistance, near, members, recovering, &blind, /*walk=*/true, &crossing);
        RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "strung_out").UInt("near", near)
            .UInt("members", members).UInt("crossing", crossing).Real("radius", radius).Str("straggler", worstName)
            .Real("straggler_yd", worstDistance).Bool("recovering", recovering).Bool("in_combat", inCombat)
            .Str("blind", blind).Emit();
    }
}

void BotPrepOrders::OpenEntrySettle(BotInstanceController& controller, Run& run, uint32 now)
{
    run.Entry = true;
    PartyOf(controller, run).Gather.EntrySinceMs = now ? now : 1;
}

void BotPrepOrders::NoteMemberAlive(BotInstanceController& controller, Run const& run, ObjectGuid member, bool alive, uint32 now)
{
    GatherState& gather = PartyOf(controller, run).Gather;
    if (alive)
        gather.RecoveringSinceMs.erase(member);
    else
        gather.RecoveringSinceMs[member] = now ? now : 1;
}

void BotPrepOrders::ForgetRecoveries(BotInstanceController& controller, Run const& run)
{
    PartyOf(controller, run).Gather.RecoveringSinceMs.clear();
}

bool BotPrepOrders::PullGatherTimedOut(BotInstanceController& controller, Run const& run)
{
    return PartyOf(controller, run).Gather.PullGather.TimedOut;
}

void BotPrepOrders::EndWaitRow(BotInstanceController& controller, Run const& run)
{
    PartyOf(controller, run).Gather.WaitLogMs = 0;
}

bool BotPrepOrders::HumanLeashHolds(Player* bot)
{
    if (!bot)
        return false;

    // The run's own leash state - the flag `HoldHumanLeash` sets when the hold
    // begins and `ResetHumanLeash` clears when it is over - and never a second
    // measurement of the same distance: the follow layer must be suspended for
    // exactly as long as the leash holds, no longer and no shorter. A bot that has
    // no run here (outside a driven run, or before its first tick in one) is not
    // suspended by anything.
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    return entry && PartyOf(*entry.Controller(), *entry).Gather.LeashHoldSinceMs != 0;
}
