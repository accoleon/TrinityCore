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

#include "BotDungeonMgrInternal.h"

namespace
{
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
    /// The extra search radius of `ClearOfUnengaged` for an encounter boss's combat reach.
    constexpr float BOT_DUNGEON_BOSS_REACH_SEARCH_YD = 40.0f;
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
    /// (BOT_DUNGEON_NAV_USE_LONG_APPROACH_MS).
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
    /// How far from the landing point the entry settle *looks* for a creature
    /// that would aggro it (`Creature::GetAttackDistance` clamps every aggro
    /// radius at 45 yd, so a scan this wide cannot miss the one that matters).
    /// The scan is a diagnostic, not a gate: what it finds is a fact about the
    /// instance's entrance coordinate (point), which no behaviour can
    /// fix - the run says so instead of pretending the settle keeps a party out
    /// of a fight it never had a choice about.
    constexpr float BOT_DUNGEON_ENTRY_POCKET_YARDS = 45.0f;
    /// How often a strung-out party re-states its distances while it is strung
    /// out (the transition and the "gathered" line are logged at once).
    constexpr uint32 BOT_DUNGEON_COHESION_RELOG_MS = 20000;
    /// How long the next pull is held for a member recovering from corpse recovery (`BotAI`'s
    /// `BOT_CORPSE_RECOVERY_DELAY_MS` is 4 s): the party does not open the next pack while one of
    /// its own is on the floor: a corpse that comes back into the same pack every 4 s freezes the
    /// run's kills. Twice the recovery delay covers the delay, the resurrection and a
    /// tick, and keeps a corpse that is *not* coming back (recovery off, or a member that cannot
    /// be revived) from holding the run for good.
    constexpr uint32 BOT_DUNGEON_RECOVERY_HOLD_MS = 8000;
    /// A member's move counts a roamer only when it stands within its reach plus this of the point now;
    /// the hold spot and the patrol gate count every path.
    constexpr float BOT_DUNGEON_ROAM_NEAR_YD = 12.0f;
    /// A member's move counts a waypoint patrol only when `PatrolCourseOf`'s walk brings it into reach of
    /// the point within the expected rest of the fight (a patrol whose walk cannot be estimated counts as before):
    /// `..._PER_PACK_MS` per living creature of the pulled pack, clamped to `..._MIN_MS` .. `..._MAX_MS`.
    constexpr uint32 BOT_DUNGEON_ROAM_HORIZON_PER_PACK_MS = 5000;
    constexpr uint32 BOT_DUNGEON_ROAM_HORIZON_MIN_MS = 10000;
    constexpr uint32 BOT_DUNGEON_ROAM_HORIZON_MAX_MS = 30000;
}


bool BotDungeonMgr::PartyFightingPack(Player* bot, Run& run) const
{
    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        for (ObjectGuid const& guid : run.Pack)
        {
            if (member->GetVictim() && member->GetVictim()->GetGUID() == guid)
                return true;
            if (member->getAttackers().count(ObjectAccessor::GetCreature(*member, guid)))
                return true;
        }
    }

    return false;
}

Creature* BotDungeonMgr::NearestAlivePackMember(Player* bot, Run& run) const
{
    Creature* best = nullptr;
    float bestDistance = 0.0f;

    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!IsFightableHostile(bot, creature))
            continue;
        // A member the puller dropped as unreachable and never engaged is not re-opened on.
        if (BotAI::HoldsUnreachable(bot, guid))
            continue;

        float const distance = bot->GetDistance(creature);
        if (!best || distance < bestDistance)
        {
            best = creature;
            bestDistance = distance;
        }
    }

    return best;
}

bool BotDungeonMgr::PartyGathered(Player* bot, Run& run, std::string& outWorstName, float& outWorstDistance,
    uint32& outNear, uint32& outMembers, bool& outRecovering, std::string* outBlind, bool walk, uint32* outCrossing,
    Player** outWorst, float radiusOverride) const
{
    BotPerf::Scope const perfGathered(BotPerf::Id::DungeonPartyGathered);
    float const radius = radiusOverride > 0.0f ? radiusOverride : GatherRadiusFor(bot);

    float const fullRadius = GatherRadiusFor(bot);

    // `BotSteer::UnitsEyesMeet(bot, member)`: the puller's eye is measured once per world tick and position, and a member
    // already asked about in this tick at the same position and eye height answers from the run's memo.
    Run::GatherState::SightMemoState& memo = run.Gather.SightMemo;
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
        for (Run::GatherState::SightMemoEntry const& entry : memo.Entries)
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

        // The walk's question - a living bot member that stands somewhere. A member on the floor, a real
        // player (the human leash's subject) and a member whose navigation-link hop is in flight are not measured.
        if (walk)
        {
            if (!member->IsAlive() || IsRealPlayer(member))
                continue;
            if (IsCrossing(member))
            {
                if (outCrossing)
                    ++*outCrossing;
                continue;
            }
            if (auto const stranded = run.Gather.RegroupStranded.find(member->GetGUID());
                stranded != run.Gather.RegroupStranded.end() && stranded->second.Stranded)
                continue;
            // A member channelling a gate's held use is rooted by it: the walk goes on and it catches up after.
            if (auto const held = run.Gates.GateHeldUsers.find(member->GetGUID());
                held != run.Gates.GateHeldUsers.end() && member->HasAura(held->second))
                continue;
        }

        // A member on the floor is *waited for*: the party does not open the next pack while one of
        // its own is recovering from corpse recovery. Without the wait the puller pulls into
        // a collapsing party and the corpse comes back inside the same pack and dies again. The wait is bounded by the recovery itself
        // (`BOT_DUNGEON_RECOVERY_HOLD_MS`): a corpse that is not coming back (recovery off, or a
        // member that cannot be revived) must not hold the run for good.
        if (!member->IsAlive())
        {
            std::map<ObjectGuid, uint32>::const_iterator const since = run.Gather.RecoveringSinceMs.find(member->GetGUID());
            if (since != run.Gather.RecoveringSinceMs.end()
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
        // The walk and the pull ask one sight question: a member inside the radius counts as gathered only when its
        // eyes and the puller's meet (`BotSteer::UnitsEyesMeet`: two-way, eye height, M2s ignored - the follower's own
        // stop test and spell line of sight). A follower held for sight re-picks a stop that sees the anchor every
        // `BOT_STOP_TEST_MS`, so the hold releases; sight is required both to start and to release the hold. The
        // core's `IsWithinLOSInMap` default is one way and M2-blocked: where the two disagree on a member inside the
        // radius the run says so once per relog (`Group.lead.sight`).
        bool sight = !member->IsAlive();
        if (!sight)
        {
            sight = eyesMeet(member);
            if (distance <= radius && (!run.Gather.SightLogMs || getMSTimeDiff(run.Gather.SightLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS))
            {
                bool const core = member->IsWithinLOSInMap(bot);
                if (core != sight)
                {
                    run.Gather.SightLogMs = now ? now : 1;
                    RunRow("lead", "sight", bot, run.Group, run.InstanceId).Str("member", member->GetName())
                        .Bool("core_los", core).Bool("eyes_meet", sight).Real("yd", distance)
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
        bool near = distance <= radius && sight;
        // A member standing on its arrived follow stop is as close as the follow layer puts it: a running walk hold's
        // tighter release radius does not apply to it, the full gather radius does.
        if (!near && radiusOverride > 0.0f && sight && member->IsAlive() && distance <= fullRadius)
            if (BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI()))
                near = ai->StandsOnFollowStop(bot->GetGUID(), now);
        if (near)
            ++outNear;
        else if (std::max(distance, 0.1f) > outWorstDistance)
        {
            outWorstDistance = std::max(distance, 0.1f);
            outWorstName = member->GetName();
            if (!sight && outBlind && outBlind->empty())
                *outBlind = member->GetName();
            if (outWorst)
                *outWorst = member;
        }
    }

    return !outRecovering && outWorstDistance <= 0.0f;
}

void BotDungeonMgr::MeasureGather(Player* bot, Run const& run, float& outWorstYd, std::string& outWorstName,
    bool& outAllSight, uint32& outLiving) const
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

bool BotDungeonMgr::ClearOfUnengaged(Player* bot, Run const& run, float x, float y, float z, Creature*& outNearest,
    float& outMargin, float extraYd, bool roamFar, float roamExtraYd, std::vector<ObjectGuid> const* exclude) const
{
    outNearest = nullptr;
    outMargin = std::numeric_limits<float>::max();

    struct Check
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && IsFightableHostile(Bot, creature) && !creature->IsInCombat() && creature->HasReactState(REACT_AGGRESSIVE);
        }
    } check{ bot };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    // `GetAttackDistance` is clamped by the core at 45 yd. The hold spot and the patrol gate look for a
    // patrol or wanderer further out (its path or wander area, not where it stands now, is what reaches the point);
    // a member's move only counts the roamers near enough to walk in while it stands there.
    float const stillSearch = 45.0f + BOT_DUNGEON_CLEAR_SPOT_MARGIN + extraYd;
    // A boss's aggro radius adds its combat reach to the clamped attack distance (The Twin Fangs scale to 28 yd), so the
    // search reaches that much further for it.
    Cell::VisitAllObjects(x, y, bot->GetMap(), searcher,
        (roamFar ? std::max(stillSearch, BOT_DUNGEON_ROAM_SEARCH_YARDS + extraYd + roamExtraYd) : stillSearch)
            + BOT_DUNGEON_BOSS_REACH_SEARCH_YD);

    // The patrol horizon is the expected rest of the fight, counted once per call.
    uint32 livingPack = 0;
    if (!roamFar)
        for (ObjectGuid const& guid : run.Pack)
            if (Creature* const member = ObjectAccessor::GetCreature(*bot, guid))
                if (member->IsAlive())
                    ++livingPack;
    uint32 const roamHorizonMs = std::clamp(BOT_DUNGEON_ROAM_HORIZON_PER_PACK_MS * livingPack,
        BOT_DUNGEON_ROAM_HORIZON_MIN_MS, BOT_DUNGEON_ROAM_HORIZON_MAX_MS);

    bool clear = true;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        if (std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
            continue;
        if (exclude && std::find(exclude->begin(), exclude->end(), creature->GetGUID()) != exclude->end())
            continue;

        float margin = std::numeric_limits<float>::max();
        // An encounter's boss is tested in 3D against its aggro reach (the core's start-of-combat check measures the
        // distance with the height); the 6 yd height filter would drop a boss standing far below the spot's platform.
        bool const boss = IsEncounterBoss(creature);
        float const distance = boss ? creature->GetExactDist(x, y, z) : creature->GetExactDist2d(x, y);
        if (!boss && creature->GetExactDist2d(x, y) > (roamFar ? std::max(stillSearch, BOT_DUNGEON_ROAM_SEARCH_YARDS + extraYd + roamExtraYd) : stillSearch))
            continue;   // beyond the search radius without the boss allowance
        if ((boss || std::fabs(creature->GetPositionZ() - z) <= BOT_DUNGEON_CLEAR_SPOT_HEIGHT)
            && distance <= stillSearch + (boss ? creature->GetCombatReach() : 0.0f))
        {
            float const reach = creature->GetAttackDistance(bot) + AggroReachExcess(creature, bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN + extraYd;
            margin = distance - reach;
            if (margin < 0.0f && !creature->IsWithinLOS(x, y, z + 2.0f))
                margin = std::numeric_limits<float>::max();   // inside the radius but it cannot see the point: no aggro from there
        }

        RoamThreat roam;
        bool roamCounts = RoamThreatOf(bot, creature, x, y, z, extraYd + (roamFar ? roamExtraYd : 0.0f), roam, !roamFar)
            && (roamFar || creature->GetExactDist2d(x, y) <= roam.Reach + BOT_DUNGEON_ROAM_NEAR_YD);
        if (roamCounts && !roamFar && roam.PathId)
        {
            // A member's move: a patrol counts only when its walk reaches the point soon.
            std::vector<RoamSpot> const here{ RoamSpot{ x, y, z, extraYd } };
            PatrolCourse course;
            if (PatrolCourseOf(creature, roam.PathId, creature->GetAttackDistance(bot), here, course)
                && course.ReturnMs > roamHorizonMs)
                roamCounts = false;
        }
        if (roamCounts)
        {
            float const roamMargin = roam.Distance - roam.Reach;
            if (roamMargin >= 0.0f || roam.Reaches)
                margin = std::min(margin, roamMargin);
        }

        if (margin == std::numeric_limits<float>::max())
            continue;

        if (margin < outMargin)
        {
            outMargin = margin;
            outNearest = creature;
        }
        if (margin < 0.0f)
            clear = false;
    }

    return clear;
}

void BotDungeonMgr::PickHoldSpot(Player* bot, Run& run, Creature* head)
{
    run.Spot.HoldSpotSet = false;
    run.Spot.HoldOpenedMs = 0;
    run.Spot.HoldReturnLogged = false;
    run.Spot.HoldComeTarget = ObjectGuid::Empty;
    run.Spot.HoldComeSinceMs = 0;
    run.Spot.HoldComeBestYd = 0.0f;
    run.Spot.HoldNotComingTarget = ObjectGuid::Empty;
    run.Spot.HoldTarget = ObjectGuid::Empty;
    run.Spot.HoldTargetSinceMs = 0;
    run.Spot.HoldReleasedTarget = ObjectGuid::Empty;
    run.Spot.HoldBossKeptTarget = ObjectGuid::Empty;
    run.Spot.HoldGateTarget = ObjectGuid::Empty;
    run.Spot.SightTarget = ObjectGuid::Empty;
    run.Spot.SightPhase = 0;
    run.Spot.SightTestMs = 0;
    run.Spot.SightDone.clear();
    run.Spot.SightMemberSpot.clear();

    // The candidates: where the tank stands now (the point the party gathered on), then its own trail back,
    // newest first, up to `BOT_DUNGEON_HOLD_SPOT_BACK_YD` from here. Every one of them is a point the tank walked.
    std::vector<std::array<float, 3>> candidates;
    candidates.push_back({ bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() });
    for (auto it = run.Trail.rbegin(); it != run.Trail.rend(); ++it)
    {
        if (bot->GetExactDist((*it)[0], (*it)[1], (*it)[2]) > BOT_DUNGEON_HOLD_SPOT_BACK_YD)
            break;
        candidates.push_back(*it);
    }

    // The head's own point is the last candidate: when every point the tank walked lies across a patrol's path from the
    // pack, the fight is held where the pack stands.
    if (head)
        candidates.push_back({ head->GetPositionX(), head->GetPositionY(), head->GetPositionZ() });

    // The pack is drawn from the head to the spot: a spot whose line from the head crosses a waypoint patrol's path
    // (within its aggro reach) opens the fight on the patrol's walk, or the patrol walks into the drawn pack there.
    std::vector<PatrolJoin> patrols;
    if (head)
    {
        float const midX = (head->GetPositionX() + bot->GetPositionX()) * 0.5f;
        float const midY = (head->GetPositionY() + bot->GetPositionY()) * 0.5f;
        patrols = PatrolsReaching(bot, midX, midY, head->GetPositionZ(), BOT_DUNGEON_HOLD_DRAW_PATROL_SEARCH_YD,
            [&run](Creature const* creature)
            {
                return std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end();
            });
    }
    auto const drawCrosses = [&](std::array<float, 3> const& spot) -> Creature*
    {
        if (!head || patrols.empty())
            return nullptr;
        float const len = head->GetExactDist2d(spot[0], spot[1]);
        uint32 const steps = std::max<uint32>(1, uint32(len / BOT_DUNGEON_HOLD_DRAW_STEP_YD));
        for (uint32 k = 0; k <= steps; ++k)
        {
            float const t = float(k) / float(steps);
            float const x = head->GetPositionX() + t * (spot[0] - head->GetPositionX());
            float const y = head->GetPositionY() + t * (spot[1] - head->GetPositionY());
            float const z = head->GetPositionZ() + t * (spot[2] - head->GetPositionZ());
            for (PatrolJoin const& join : patrols)
            {
                RoamThreat threat;
                if (RoamThreatOf(bot, join.Patrol, x, y, z, 0.0f, threat) && threat.Reaches)
                    return join.Patrol;
            }
        }
        return nullptr;
    };

    uint32 tried = 0;
    uint32 crossed = 0;
    Creature* crossedBy = nullptr;
    Creature* bestNearest = nullptr;
    float bestMargin = -std::numeric_limits<float>::max();
    size_t bestIndex = 0;
    bool found = false;
    for (size_t i = 0; i < candidates.size(); ++i)
    {
        ++tried;
        Creature* nearest = nullptr;
        float margin = 0.0f;
        // A patrol's path or a wanderer's area counts with the party's spread round the spot - the members
        // stand off the tank's point, and a patrol walking past aggroes on them.
        bool clear = ClearOfUnengaged(bot, run, candidates[i][0], candidates[i][1], candidates[i][2], nearest, margin,
            0.0f, /*roamFar=*/true, BOT_DUNGEON_PARTY_SPREAD_YD);
        if (clear)
            if (Creature* const patrol = drawCrosses(candidates[i]))
            {
                clear = false;
                ++crossed;
                crossedBy = patrol;
            }
        if (clear)
        {
            bestIndex = i;
            bestNearest = nearest;
            bestMargin = margin;
            found = true;
            break;
        }
        // None clear: the one with the widest margin is the spot.
        if (margin > bestMargin)
        {
            bestMargin = margin;
            bestNearest = nearest;
            bestIndex = i;
        }
    }

    run.Spot.HoldSpotSet = true;
    run.Spot.HoldX = candidates[bestIndex][0];
    run.Spot.HoldY = candidates[bestIndex][1];
    run.Spot.HoldZ = candidates[bestIndex][2];

    BotEvent row = RunRow("pull", "hold_spot", bot, run.Group, run.InstanceId);
    row.Str("result", found ? "clear" : "none_clear").UInt("pull_n", run.Pulls).Real("spot_x", run.Spot.HoldX)
        .Real("spot_y", run.Spot.HoldY).Real("spot_z", run.Spot.HoldZ).Real("back_yd", bot->GetExactDist(run.Spot.HoldX, run.Spot.HoldY, run.Spot.HoldZ))
        .UInt("candidates", uint32(candidates.size())).UInt("tried", tried)
        .Real("head_yd", head ? head->GetExactDist(run.Spot.HoldX, run.Spot.HoldY, run.Spot.HoldZ) : 0.0f)
        .UInt("patrols", uint32(patrols.size())).UInt("draw_crossed", crossed).Bool("at_head", head && bestIndex + 1 == candidates.size());
    if (crossedBy)
        row.UInt("crossed_spawn", uint32(crossedBy->GetSpawnId())).UInt("crossed_entry", crossedBy->GetEntry());
    if (bestNearest)
        row.UInt("nearest_entry", bestNearest->GetEntry()).Str("nearest_name", bestNearest->GetName())
            .UInt("nearest_spawn", uint32(bestNearest->GetSpawnId()))
            .Real("nearest_yd", bestNearest->GetExactDist2d(run.Spot.HoldX, run.Spot.HoldY))
            .Real("nearest_aggro_yd", bestNearest->GetAttackDistance(bot)).Real("margin_yd", bestMargin);
    row.Emit();
}

void BotDungeonMgr::NoteAdds(Player* bot, Run& run, PullDensity const& live)
{
    if (run.Pack.empty())
        return;

    float const assist = sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS);
    for (ObjectGuid const& guid : live.EngagedGuids)
    {
        if (std::find(run.Pack.begin(), run.Pack.end(), guid) != run.Pack.end() || !run.Pull.AddsSeen.insert(guid).second)
            continue;

        Creature* const add = ObjectAccessor::GetCreature(*bot, guid);
        if (!add)
            continue;

        // How it may have come: an assist call or a formation of a pack member (the core brings those in), else
        // proximity (it saw a member).
        char const* link = "none";
        float packYd = std::numeric_limits<float>::max();
        for (ObjectGuid const& memberGuid : run.Pack)
            if (Creature* const member = ObjectAccessor::GetCreature(*bot, memberGuid))
            {
                packYd = std::min(packYd, member->GetExactDist2d(add));
                if (member->GetFormation() && member->GetFormation() == add->GetFormation())
                    link = "formation";
                else if (std::string_view(link) == "none" && assist > 0.0f && member->GetFaction() == add->GetFaction()
                    && member->IsWithinDist(add, assist, true, false, false))
                    link = "assist";
            }

        float nearestMemberYd = bot->GetExactDist2d(add);
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMapId() == run.MapId && member->IsAlive())
                        nearestMemberYd = std::min(nearestMemberYd, member->GetExactDist2d(add));

        RunRow("pull", "add", bot, run.Group, run.InstanceId).UInt("pull_n", run.Pulls).UInt("entry", add->GetEntry())
            .Str("name", add->GetName()).UInt("spawn_id", uint32(add->GetSpawnId())).Str("link", link)
            .Real("tank_yd", bot->GetExactDist2d(add)).Real("nearest_member_yd", nearestMemberYd)
            .Real("pack_yd", packYd == std::numeric_limits<float>::max() ? -1.0f : packYd)
            .Real("x", add->GetPositionX()).Real("y", add->GetPositionY())
            .Str("victim", add->GetVictim() ? add->GetVictim()->GetName() : std::string()).Emit();
    }
}

BotDungeonMgr::PartyHoldDecision BotDungeonMgr::PartyHoldHolds(Player* bot, Run& run, uint32 now,
    bool beforeWalk, bool movementOverridden, bool engaged)
{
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
        MeasureEntrySettle(bot, run, settle);

        if (settle.Ready)
        {
            settleEnded = true;
            run.Entry = false;
            run.Gather.EntrySeen.clear();
            run.Gather.EntryLogMs = 0;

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
            return HoldHumanLeash(bot, run, now, settle.Human, settle.HumanYards,
                "the run has landed and she has not moved from her landing point yet", movementOverridden);
        }
        else
        {
            // A member that has not landed, or is still on the way in. The settle
            // holds *silently* (there is nothing to say to someone whose client is
            // still loading) and is bounded by its own safety net, so a transfer
            // that never completes cannot hold the run at the door for ever.
            uint32 const settleMs = uint32(std::max(0, sBotConfig->Dungeon.EntrySettleTimeoutSeconds)) * 1000u;

            if (settleMs && run.Gather.EntrySinceMs && getMSTimeDiff(run.Gather.EntrySinceMs, now) >= settleMs)
            {
                settleEnded = true;
                run.Entry = false;
                run.Gather.EntrySeen.clear();
                run.Gather.EntryLogMs = 0;

                RunRow("run", "sync", bot, run.Group, run.InstanceId, "framework").Str("result", "safety_net")
                    .Real("seconds", getMSTimeDiff(run.Gather.EntrySinceMs, now) / 1000.0).Str("waiting", settle.Waiting)
                    .UInt("landed", settle.Landed).UInt("members", settle.Members).UInt("timeout_s", settleMs / 1000).Emit();
            }
            else
            {
                HoldAnchor(bot, movementOverridden);

                if (!run.Gather.EntryLogMs || getMSTimeDiff(run.Gather.EntryLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS)
                {
                    run.Gather.EntryLogMs = now;
                    RunRow("run", "sync", bot, run.Group, run.InstanceId, "framework").Str("result", "holding")
                        .Str("waiting", settle.Waiting).UInt("landed", settle.Landed).UInt("members", settle.Members)
                        .UInt("timeout_s", settleMs / 1000).Emit();
                }

                return PartyHoldDecision::Hold;
            }
        }
    }

    // The settle ended on this tick. The first-gather holds (`ConjureHolds`, `EntryQuestHolds`) stand down while the
    // settle runs and were asked before it ended, so the walk and the pull wait for the next tick, where they are
    // asked: otherwise the puller walks off the gather before the placers put down their objects and the members
    // take from them.
    if (settleEnded && !engaged && !bot->IsInCombat())
    {
        HoldAnchor(bot, movementOverridden);
        return PartyHoldDecision::Hold;
    }

    // --- the human leash by distance ---------------------
    if (human && humanYards > leashYards)
        return HoldHumanLeash(bot, run, now, human, humanYards,
            Trinity::StringFormat("'{}' is {:.0f} yd behind the puller, past Bot.Dungeon.HumanLeashYards = {:.0f}",
                human->GetName(), humanYards, leashYards),
            movementOverridden);

    // Neither shape of the leash holds any more: the run resumes exactly as it was
    // before the leash existed, and an announcement already made is *void*
    // (nothing further is said and nobody leaves).
    if (run.Gather.LeashHoldSinceMs)
        // The suspension's other end, and the same one-line-per-transition
        // throttle as its start: the follow layer's anchor is hers again from this
        // tick on, which every member's own `UpdateInstanceParty` line then shows
        // as "following '<name>'". \a human is named when she is still around to
        // be walked behind - a leash that ends because she left the group or the
        // map has nobody to name.
        RunRow("lead", "anchor", bot, run.Group, run.InstanceId).Str("result", "released")
            .Str("human", human ? human->GetName() : std::string())
            .Bool("follow_enabled", sBotConfig->Follow.Enabled).Emit();

    ResetHumanLeash(run);

    // Out of combat the walk waits for the party too - every living bot member within
    // `Bot.Dungeon.PartyGatherRadius` of the anchor, a member mid-crossing a navigation link left out (its hop
    // lands it at the far mouth, where the anchor that crossed first stands held). The anchor in a fight (a
    // member escaping a hazard is the fight's, not the walk's) or mid-hop itself (a hold would cut the hop's
    // spline) walks as before.
    if (beforeWalk && (bot->IsInCombat() || IsCrossing(bot)))
        return PartyHoldDecision::Advance;

    // The engaged pick is a fight already on - the creatures are hitting the party - so the gather
    // hold does not keep the tank standing in it.
    if (engaged)
    {
        run.Gather.PullGather.SinceMs = 0;
        return PartyHoldDecision::Advance;
    }

    return GatherHold(bot, run, beforeWalk ? run.Gather.WalkGather : run.Gather.PullGather, now, beforeWalk, beforeWalk ? "walk" : "pull",
        movementOverridden);
}

BotDungeonMgr::PartyHoldDecision BotDungeonMgr::GatherHold(Player* bot, Run& run, Run::GatherState::GatherClock& clock, uint32 now, bool beforeWalk,
    char const* holdName, bool movementOverridden)
{
    // A hold the run stopped asking (it walked on, fought, left the question) is over; the next ask is a new one.
    if (clock.SinceMs && clock.AskedMs && getMSTimeDiff(clock.AskedMs, now) > BOT_DUNGEON_GATHER_HOLD_GAP_MS)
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
                    || IsRealPlayer(member) || member->IsInCombat() || member->IsBeingTeleported() || IsCrossing(member)
                    || bot->GetExactDist(member) <= strandRadius)
                    continue;
                probed.insert(member->GetGUID());
                Run::GatherState::RegroupProbe& probe = run.Gather.RegroupStranded[member->GetGUID()];
                if (probe.Ms && getMSTimeDiff(probe.Ms, now) < BOT_DUNGEON_REGROUP_PROBE_MS)
                    continue;
                probe.Ms = now ? now : 1;
                bool approach = false;
                {
                    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
                    approach = _navApproach.count(member->GetGUID()) != 0;
                }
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
        for (auto it = run.Gather.RegroupStranded.begin(); it != run.Gather.RegroupStranded.end();)
            it = probed.count(it->first) ? std::next(it) : run.Gather.RegroupStranded.erase(it);
    }
    else
        run.Gather.RegroupStranded.clear();

    // A walk hold already running releases at the tighter radius (BOT_DUNGEON_WALK_RELEASE_FRACTION); a member standing
    // on its arrived follow stop releases at the full gather radius (`PartyGathered`).
    float const releaseRadius = beforeWalk && clock.SinceMs
        ? GatherRadiusFor(bot) * BOT_DUNGEON_WALK_RELEASE_FRACTION
        : 0.0f;
    bool const gathered = PartyGathered(bot, run, worstName, worstDistance, near, members, recovering, &blind, beforeWalk, &crossing,
        &worst,
        releaseRadius);
    // A member whose hop is in flight lands at the link's far mouth: the walk waits there for it (the anchor that
    // crossed first stands at that mouth) instead of walking on while it is in the air - the same hold and bound.
    bool const waitCrossing = beforeWalk && gathered && crossing;
    if (gathered && !waitCrossing)
    {
        clock.SinceMs = 0;
        clock.TimedOut = false;
        run.Gather.RegroupGain.clear();
        return PartyHoldDecision::Advance;
    }

    float const gatherRadius = GatherRadiusFor(bot);

    // A member that cannot come is recovered instead of waited for: a living bot member out of combat, beyond the
    // gather radius, not mid-hop, holding no nav-link approach and not being teleported, whose distance to the anchor has
    // not fallen by BOT_DUNGEON_REGROUP_GAIN_YD within BOT_DUNGEON_REGROUP_STUCK_MS and whose own path to the anchor does
    // not reach it gets the follow layer's bounded teleport to the anchor. A member that walks toward the anchor gains
    // every second and is waited for.
    if (!bot->IsInCombat())
        if (Group* const group = bot->GetGroup())
        {
            std::set<ObjectGuid> seen;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsInWorld() || member->GetMap() != bot->GetMap() || !member->IsAlive()
                    || IsRealPlayer(member) || member->IsInCombat() || member->IsBeingTeleported() || IsCrossing(member))
                    continue;
                float const yd = bot->GetExactDist(member);
                if (yd <= gatherRadius)
                    continue;
                seen.insert(member->GetGUID());
                Run::GatherState::LinkHoldGain& g = run.Gather.RegroupGain[member->GetGUID()];
                if (!g.BestMs || yd < g.BestYd - BOT_DUNGEON_REGROUP_GAIN_YD)
                {
                    g.BestYd = yd;
                    g.BestMs = now ? now : 1;
                    continue;
                }
                if (getMSTimeDiff(g.BestMs, now) < BOT_DUNGEON_REGROUP_STUCK_MS)
                    continue;
                {
                    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
                    if (_navApproach.count(member->GetGUID()))
                        continue;
                }
                PathGenerator own(member);
                own.CalculatePath(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), false);
                PathType const ownType = own.GetPathType();
                G3D::Vector3 const ownEnd = own.GetActualEndPosition();
                bool const noWalk = (ownType & PATHFIND_NOPATH) || ((ownType & PATHFIND_INCOMPLETE)
                    && own.GetPolyLength() < MAX_PATH_LENGTH && bot->GetExactDist(ownEnd.x, ownEnd.y, ownEnd.z) > gatherRadius);
                if (!noWalk)
                {
                    g.BestMs = now ? now : 1;   // asked again after another BOT_DUNGEON_REGROUP_STUCK_MS
                    continue;
                }
                g.BestMs = 0;
                if (BotAI* const ai = dynamic_cast<BotAI*>(member->GetAI()))
                    ai->RegroupUnstick(bot, getMSTimeDiff(clock.SinceMs ? clock.SinceMs : now, now), holdName);
            }
            for (auto it = run.Gather.RegroupGain.begin(); it != run.Gather.RegroupGain.end();)
                it = seen.count(it->first) ? std::next(it) : run.Gather.RegroupGain.erase(it);
        }

    // The hold is *bounded*: an unbounded hold stalls the run for good
    // when a member is frozen by the questing layer. The
    // bound does not make the party gather: when it is spent the pull opens
    // *without* the straggler, and the follower assist re-acquires whoever
    // catches up (a member that closes on the puller is already walked to it
    // by `BotAI::FollowPartyAnchor` and joins the fight like any other).
    uint32 gatherTimeoutMs = uint32(std::max(0, sBotConfig->Dungeon.GatherTimeoutSeconds)) * 1000u;
    // While an instance hazard with shelters runs, the walk between shelters fits in the calm: each shelter seek ends
    // the hold and the next calm starts a new one, so the walk hold's bound is shorter than the calm.
    constexpr uint32 SHELTER_WALK_GATHER_TIMEOUT_MS = 10000;
    if (beforeWalk && run.Shelter.ShelterActive && gatherTimeoutMs > SHELTER_WALK_GATHER_TIMEOUT_MS)
        gatherTimeoutMs = SHELTER_WALK_GATHER_TIMEOUT_MS;

    bool const linkHold = &clock == &run.Gather.LinkGather;
    if (!clock.SinceMs)
    {
        clock.SinceMs = now ? now : 1;
        if (linkHold)
        {
            run.Gather.LinkHoldBest.clear();
            run.Gather.LinkHoldExtended = false;
        }
    }

    bool expired = gatherTimeoutMs && getMSTimeDiff(clock.SinceMs, now) >= gatherTimeoutMs;

    // The `use` link hold waits past its bound for a member still walking to the anchor (a nav-link approach
    // to the mouth the anchor stands in, or ground gained recently), up to BOT_DUNGEON_USE_LINK_HOLD_MAX_MS.
    uint32 approaching = 0, gaining = 0;
    std::string walkerName;
    float walkerYd = 0.0f;
    if (linkHold)
    {
        float const radius = GatherRadiusFor(bot);
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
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
                Run::GatherState::LinkHoldGain& g = run.Gather.LinkHoldBest[member->GetGUID()];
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
                if (auto const a = _navApproach.find(member->GetGUID()); a != _navApproach.end()
                    && bot->GetExactDist(a->second.Nx, a->second.Ny, a->second.Nz) <= a->second.Radius)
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
        if (expired && (approaching || gaining) && getMSTimeDiff(clock.SinceMs, now) < BOT_DUNGEON_USE_LINK_HOLD_MAX_MS)
        {
            expired = false;
            if (!run.Gather.LinkHoldExtended)
            {
                run.Gather.LinkHoldExtended = true;
                RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "extended").Str("hold", holdName)
                    .UInt("approaching", approaching).UInt("gaining", gaining).Str("walker", walkerName).Real("walker_yd", walkerYd)
                    .Real("held_s", getMSTimeDiff(clock.SinceMs, now) / 1000.0).UInt("max_s", BOT_DUNGEON_USE_LINK_HOLD_MAX_MS / 1000).Emit();
            }
        }
    }

    if (!expired)
    {
        if (beforeWalk)
        {
            // The walk stands where it is while the party closes up: a point move still in flight is stopped, and
            // the walk's give-up clocks (the guide step's, the route anchor's) are the party's regroup, not a
            // stall - the hold's own bound is shorter than either.
            HoldAnchor(bot, movementOverridden);
            run.Walk.GuideProgressMs = now;
            if (run.Route.RouteProgressMs)
                run.Route.RouteProgressMs = now ? now : 1;
        }

        if (!run.Gather.WaitLogMs || getMSTimeDiff(run.Gather.WaitLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS)
        {
            run.Gather.WaitLogMs = now;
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

        return PartyHoldDecision::Hold;
    }

    // The bound is spent: say so once, naming the straggler and its distance,
    // and let the caller open the pull.
    if (!clock.TimedOut)
    {
        clock.TimedOut = true;
        RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "gave_up").Str("hold", holdName)
            .UInt("near", near).UInt("members", members).Real("radius", gatherRadius).Str("straggler", worstName)
            .Real("straggler_yd", worstDistance).Bool("straggler_sight", blind != worstName)
            .UInt("timeout_s", gatherTimeoutMs / 1000).UInt("approaching", approaching).UInt("gaining", gaining)
            .Real("held_s", getMSTimeDiff(clock.SinceMs, now) / 1000.0).Emit();
    }

    return PartyHoldDecision::Advance;
}

void BotDungeonMgr::ResetHumanLeash(Run& run)
{
    run.Gather.LeashHoldSinceMs = 0;
    run.Gather.LeashCallMs = 0;
    run.Gather.LeashCallToggle = 0;
    run.Gather.LeashAnnounced = false;
    run.Gather.LeashGraceMs = 0;
    run.Gather.LeashGraceX = 0.0f;
    run.Gather.LeashGraceY = 0.0f;
}

void BotDungeonMgr::HoldAnchor(Player* bot, bool movementOverridden)
{
    if (movementOverridden || bot->GetVictim())
        return;

    // An anchor walking through a hazard liquid keeps walking to its spline's end: stopped in the liquid it would step
    // back out to the bank it came from (BotAI::UpdateLiquidHazard), and the walk would lead it in again. It holds on
    // the dry ground at the end; a spline that ends in the liquid is the step-out's.
    BotHazard::LiquidContact contact;
    if (!bot->movespline->Finalized() && BotHazard::InHarmfulLiquid(bot, contact))
        return;

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
    {
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
    }
}

BotDungeonMgr::PartyHoldDecision BotDungeonMgr::HoldHumanLeash(Player* bot, Run& run, uint32 now,
    Player* human, float distance, std::string const& reason, bool movementOverridden)
{
    uint32 const waitMs = uint32(std::max(0, sBotConfig->Dungeon.HumanLeashWaitSeconds)) * 1000u;
    uint32 const graceMs = uint32(std::max(0, sBotConfig->Dungeon.HumanLeashGraceSeconds)) * 1000u;
    uint32 const callMs = uint32(std::max(0, sBotConfig->Dungeon.HumanLeashCallSeconds)) * 1000u;

    if (!run.Gather.LeashHoldSinceMs)
    {
        run.Gather.LeashHoldSinceMs = now;
        run.Gather.LeashCallMs = now;            // the first line goes out one interval later
        run.Gather.LeashCallToggle = 0;          // ... and it is the "Follow me, <name>" one
        run.Gather.LeashAnnounced = false;
        run.Gather.LeashGraceMs = 0;
        run.Gather.LeashGraceX = 0.0f;
        run.Gather.LeashGraceY = 0.0f;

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
    HoldAnchor(bot, movementOverridden);

    // The calls, throttled to one line per interval and only until the
    // announcement: after it the run has said its last word, and a further
    // "Follow me" would argue with it. The first line goes out one *interval*
    // after the hold begins (`LeashCallMs` starts at the hold's own clock), so a
    // player who moves promptly - the entry settle's own case, or a step aside to
    // loot - never hears a call at all.
    if (!run.Gather.LeashAnnounced && callMs && (!run.Gather.LeashCallMs || getMSTimeDiff(run.Gather.LeashCallMs, now) >= callMs))
    {
        run.Gather.LeashCallMs = now;

        std::string const text = run.Gather.LeashCallToggle
            ? Trinity::StringFormat("This way, {}", human->GetName())
            : Trinity::StringFormat("Follow me, {}", human->GetName());
        run.Gather.LeashCallToggle ^= 1;

        LeashChat(bot->GetGroup(), bot,
            Trinity::StringFormat("calling her back - {}", reason),
            text);
    }

    // The leash's own end. The wait is *before* the announcement - nothing is
    // given up at this point, the run is still standing there with everything it
    // had - and the announcement buys the player one more interval, the grace, in
    // which a *move* is the whole answer (the user's trigger: one step is
    // enough). 0 waits for ever: no announcement, no departure.
    if (waitMs && getMSTimeDiff(run.Gather.LeashHoldSinceMs, now) >= waitMs)
    {
        if (!run.Gather.LeashAnnounced)
        {
            run.Gather.LeashAnnounced = true;
            run.Gather.LeashGraceMs = now;
            run.Gather.LeashGraceX = human->GetPositionX();
            run.Gather.LeashGraceY = human->GetPositionY();

            // Both facts the user asked for, in the party's own chat: the player
            // is named as away *and* the run as giving up - and it is said before
            // anything is left.
            LeashChat(bot->GetGroup(), bot,
                Trinity::StringFormat("giving up after {:.0f} s of holding ({}) - her grace of Bot.Dungeon.HumanLeashGraceSeconds = {} s starts now",
                    getMSTimeDiff(run.Gather.LeashHoldSinceMs, now) / 1000.0f, reason, graceMs / 1000),
                Trinity::StringFormat("{} appears to be away - I am giving up and leaving the dungeon.", human->GetName()));

            return PartyHoldDecision::Hold;
        }

        // The grace, and it is movement-gated: the only question is whether the
        // player has *moved* from where she stood when the announcement was made.
        // One step voids the give-up (a person answering is not an absent one,
        // whatever her distance) and puts the run back into the wait it was in -
        // a fresh, full one, because the run's patience is not a punishment. A
        // grace that passes with her exactly where she was is the absent player
        // the announcement named, and the run leaves.
        float const dx = human->GetPositionX() - run.Gather.LeashGraceX;
        float const dy = human->GetPositionY() - run.Gather.LeashGraceY;
        if (dx * dx + dy * dy > BOT_DUNGEON_HUMAN_LEASH_MOVE_YARDS * BOT_DUNGEON_HUMAN_LEASH_MOVE_YARDS)
        {
            RunRow("lead", "leash", bot, run.Group, run.InstanceId).Str("result", "void").Str("human", human->GetName())
                .Real("moved_yd", std::sqrt(dx * dx + dy * dy)).UInt("wait_s", waitMs / 1000).Emit();

            run.Gather.LeashHoldSinceMs = now;
            run.Gather.LeashCallMs = now;            // the calls resume with the hold
            run.Gather.LeashCallToggle = 0;
            run.Gather.LeashAnnounced = false;
            run.Gather.LeashGraceMs = 0;
            run.Gather.LeashGraceX = 0.0f;
            run.Gather.LeashGraceY = 0.0f;
            return PartyHoldDecision::Hold;
        }

        if (!graceMs || getMSTimeDiff(run.Gather.LeashGraceMs, now) >= graceMs)
            return LeaveOnHumanLeash(bot, run, now, human, distance);

        return PartyHoldDecision::Hold;
    }

    return PartyHoldDecision::Hold;
}

BotDungeonMgr::PartyHoldDecision BotDungeonMgr::LeaveOnHumanLeash(Player* bot, Run& run, uint32 now,
    Player* human, float distance)
{
    float const leashYards = std::max(0.0f, sBotConfig->Dungeon.HumanLeashYards);
    uint32 const waitSeconds = uint32(std::max(0, sBotConfig->Dungeon.HumanLeashWaitSeconds));
    uint32 const graceSeconds = uint32(std::max(0, sBotConfig->Dungeon.HumanLeashGraceSeconds));

    Group* const group = bot->GetGroup();
    if (!group)
        return PartyHoldDecision::Advance;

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
        return PartyHoldDecision::Advance;

    std::string const why = Trinity::StringFormat(
        "the run stood down on its human leash: '{}' stayed more than Bot.Dungeon.HumanLeashYards = {:.0f} yd behind the puller (she was {:.0f} yd back when the grace ended) for {:.0f} s and did not move at all during the {:.0f} s grace that followed the announcement (Bot.Dungeon.HumanLeashWaitSeconds = {}, HumanLeashGraceSeconds = {})",
        human->GetName(), leashYards, distance, getMSTimeDiff(run.Gather.LeashHoldSinceMs, now) / 1000.0f, float(graceSeconds), waitSeconds, graceSeconds);

    if (!run.End.EndWritten)
    {
        run.End.EndedBy = "human_leash";
        RunRow("lead", "leash", bot, run.Group, run.InstanceId).Str("result", "stood_down").Str("human", human->GetName())
            .Str("why", why).UInt("members", present.size()).Emit();
        WriteRunEnd(run, why, bot);
    }

    // The run's *existing* exit, taken exactly as the wipe bound (R8) and the
    // ending phase take it: the core's own roll-out out of the finder group. The
    // human is returned to her `joinPos` and the bots are sent out of the
    // instance and back onto their own routes (`BotLfgMgr::LeaveDungeonRun`).
    // `run` must not be touched after this call - a member's next tick may close
    // the run.
    sBotLfgMgr->QueueLeaveDungeonRun(groupGuid, present, why);
    return PartyHoldDecision::Left;
}

void BotDungeonMgr::Announce(Run const& run, char const* label, std::string text, uint8 priority, bool latest) const
{
    if (std::shared_ptr<BotInstanceController> const controller = sBotMgr->GetInstanceRegistry().FindForGroup(run.Group))
        controller->NoteAnnouncement(run.Group, label, std::move(text), priority, latest);
}

void BotDungeonMgr::LeashChat(Group* group, Player* speaker, std::string const& what, std::string const& text)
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

void BotDungeonMgr::MeasureEntrySettle(Player* bot, Run& run, EntrySettle& out) const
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
        std::map<ObjectGuid, std::pair<float, float>>::iterator const seen = run.Gather.EntrySeen.find(member->GetGUID());
        float moved = 0.0f;

        if (seen == run.Gather.EntrySeen.end())
            run.Gather.EntrySeen[member->GetGUID()] = std::make_pair(member->GetPositionX(), member->GetPositionY());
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

void BotDungeonMgr::LogEntryPocket(Player* bot, Run const& run) const
{
    struct PocketCheck
    {
        Player* Bot;
        float X;
        float Y;
        float Z;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || !IsFightableHostile(Bot, creature))
                return false;

            // The creature's *own* aggro radius (`Creature::GetAttackDistance`,
            // the same number `CanStartAttack` compares against, clamped by the
            // core at 45 yd): this is the range in which the party cannot avoid
            // being seen, whatever they do.
            return creature->GetDistance(X, Y, Z) <= creature->GetAttackDistance(Bot);
        }
    } check{ bot, run.EntranceX, run.EntranceY, run.EntranceZ };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(run.EntranceX, run.EntranceY, bot->GetMap(), searcher, BOT_DUNGEON_ENTRY_POCKET_YARDS);

    if (found.empty())
    {
        RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "landing").Real("x", run.EntranceX)
            .Real("y", run.EntranceY).Real("z", run.EntranceZ).UInt("aggro_count", 0).Str("aggro_names", std::string()).Emit();
        return;
    }

    std::string names;
    for (Unit* unit : found)
        names += Trinity::StringFormat("{}{} (entry {})", names.empty() ? "" : ", ", unit->GetName(), unit->GetEntry());

    RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "landing").Real("x", run.EntranceX)
        .Real("y", run.EntranceY).Real("z", run.EntranceZ).UInt("aggro_count", found.size()).Str("aggro_names", names).Emit();
}

void BotDungeonMgr::LogPartyCohesion(Player* bot, Run& run, uint32 now)
{
    if (run.Tank != bot->GetGUID())
        return;

    // The anchor's own hop in flight puts it at the hop's position, not where it stands: the shape is
    // read again when it lands.
    if (IsCrossing(bot))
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
    bool const gathered = PartyGathered(bot, run, worstName, worstDistance, near, members, recovering, &blind, /*walk=*/true, &crossing);

    float const radius = GatherRadiusFor(bot);

    // A strung-out party changes shape when the anchor's fight starts or ends (2 = strung out in a fight,
    // 0 = out of one), so an out-of-combat strung-out interval starts at a row of its own.
    bool const inCombat = bot->IsInCombat();
    int8 const state = gathered ? 1 : (inCombat ? 2 : 0);
    bool const transition = run.Gather.Gathered != state;

    if (!transition && (gathered || now < run.Gather.CohesionLogMs))
        return;

    run.Gather.Gathered = state;
    run.Gather.CohesionLogMs = now + BOT_DUNGEON_COHESION_RELOG_MS;

    // A row on the shape's change only (gathered <-> strung out); the relog clock is the text's.
    if (!transition)
        return;
    if (gathered)
        RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "gathered").UInt("near", near)
            .UInt("members", members).UInt("crossing", crossing).Real("radius", radius).Bool("pack_engaged", !run.Pack.empty())
            .Bool("in_combat", inCombat).Emit();
    else
        RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "strung_out").UInt("near", near)
            .UInt("members", members).UInt("crossing", crossing).Real("radius", radius).Str("straggler", worstName)
            .Real("straggler_yd", worstDistance).Bool("recovering", recovering).Bool("in_combat", inCombat)
            .Str("blind", blind).Emit();
}

bool BotDungeonMgr::PatrolStandSpot(Player* member, float& x, float& y, float& z)
{
    if (!member || !member->IsAlive() || !member->IsInCombat() || !member->GetMap() || !member->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    if (!entry.Member() || !entry)
        return false;
    Run& run = *entry;
    if (run.Wipe || run.Ending || run.MapId != member->GetMapId() || run.Tank == member->GetGUID())
        return false;
    Player* const tank = ObjectAccessor::GetPlayer(*member, run.Tank);
    if (!tank || !tank->IsAlive() || tank->GetMap() != member->GetMap())
        return false;

    uint32 const now = getMSTime();
    Run::SpotState::PatrolStand& stand = run.Spot.PatrolStands[member->GetGUID()];
    if (stand.UntilMs && int32(stand.UntilMs - now) > 0 && member->GetExactDist2d(stand.X, stand.Y) > 1.0f)
    {
        x = stand.X;
        y = stand.Y;
        z = stand.Z;
        return true;
    }
    if (stand.TestedMs && getMSTimeDiff(stand.TestedMs, now) < BOT_DUNGEON_PATROL_STAND_TEST_MS)
        return false;
    stand.TestedMs = now ? now : 1;
    stand.UntilMs = 0;

    // A patrol walks in soon when its path reaches the point (with the member's own spread) and its walk until it is in
    // reach is inside the horizon.
    auto const threat = [&](float px, float py, float pz) -> PatrolJoin const*
    {
        static thread_local std::vector<PatrolJoin> joins;
        joins = PatrolsReaching(member, px, py, pz, BOT_DUNGEON_PATROL_STAND_EXTRA_YD, nullptr);
        for (PatrolJoin const& join : joins)
            if (join.ReturnMs <= BOT_DUNGEON_PATROL_STAND_HORIZON_MS)
                return &join;
        return nullptr;
    };
    PatrolJoin const* const here = threat(member->GetPositionX(), member->GetPositionY(), member->GetPositionZ());
    if (!here)
        return false;
    Creature* const patrol = here->Patrol;
    uint32 const returnMs = here->ReturnMs;

    // The member's slot round the tank (its bearing in the party), else the tank's own point.
    uint32 slot = 0;
    if (Group* const group = member->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            if (reference.GetSource() == member)
                break;
            ++slot;
        }
    Map* const map = member->GetMap();
    float const a = float(slot) * 2.0f * float(M_PI) / 5.0f;
    std::array<std::array<float, 3>, 2> candidates{};
    candidates[0] = { tank->GetPositionX() + std::cos(a) * BOT_DUNGEON_PATROL_STAND_OFFSET_YD,
        tank->GetPositionY() + std::sin(a) * BOT_DUNGEON_PATROL_STAND_OFFSET_YD, tank->GetPositionZ() };
    candidates[0][2] = map->GetHeight(member->GetPhaseShift(), candidates[0][0], candidates[0][1], tank->GetPositionZ() + 4.0f, true, 10.0f);
    candidates[1] = { tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ() };
    bool found = false;
    for (std::array<float, 3> const& c : candidates)
    {
        if (!std::isfinite(c[2]) || c[2] <= INVALID_HEIGHT || std::fabs(c[2] - tank->GetPositionZ()) > 3.0f)
            continue;
        if (threat(c[0], c[1], c[2]))
            continue;
        stand.X = c[0];
        stand.Y = c[1];
        stand.Z = c[2];
        found = true;
        break;
    }
    RunRow("pull", "patrol_stand", member, run.Group, run.InstanceId).Str("result", found ? "moved" : "no_spot")
        .UInt("entry", patrol->GetEntry()).UInt("spawn_id", uint32(patrol->GetSpawnId())).UInt("return_ms", returnMs)
        .Real("patrol_yd", member->GetExactDist2d(patrol)).Real("tank_yd", member->GetExactDist2d(tank))
        .Real("x", found ? stand.X : 0.0f).Real("y", found ? stand.Y : 0.0f).Emit();
    if (!found)
        return false;
    stand.UntilMs = now + BOT_DUNGEON_PATROL_STAND_HOLD_MS;
    x = stand.X;
    y = stand.Y;
    z = stand.Z;
    return true;
}
