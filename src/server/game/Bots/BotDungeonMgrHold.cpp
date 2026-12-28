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

#include "BotGatherCapacity.h"
#include "BotAI.h"
#include "BotEncounterBoss.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotMgr.h"
#include "BotPaceOrders.h"
#include "BotPatrolOrders.h"
#include "BotPullApproach.h"
#include "BotPullApproachOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotPullDensity.h"
#include "BotWayRules.h"
#include "TemporarySummon.h"

namespace
{
    /// The extra search radius of `ClearOfUnengaged` for an encounter boss's combat reach.
    constexpr float BOT_DUNGEON_BOSS_REACH_SEARCH_YD = 40.0f;
    /// The first ring round the head on which `PickHoldSpot` looks for a spot off the patrols' walks.
    constexpr float HOLD_BESIDE_MIN_YD = 5.0f;
    /// How far from the landing point the entry settle *looks* for a creature
    /// that would aggro it (`Creature::GetAttackDistance` clamps every aggro
    /// radius at 45 yd, so a scan this wide cannot miss the one that matters).
    /// The scan is a diagnostic, not a gate: what it finds is a fact about the
    /// instance's entrance coordinate (point), which no behaviour can
    /// fix - the run says so instead of pretending the settle keeps a party out
    /// of a fight it never had a choice about.
    constexpr float BOT_DUNGEON_ENTRY_POCKET_YARDS = 45.0f;
    /// A member's move counts a roamer only when it stands within its reach plus this of the point now;
    /// the hold spot and the patrol gate count every path.
    constexpr float BOT_DUNGEON_ROAM_NEAR_YD = 12.0f;
    /// A member's move counts a waypoint patrol only when `PatrolCourseOf`'s walk brings it into reach of
    /// the point within the expected rest of the fight (a patrol whose walk cannot be estimated counts as before):
    /// `..._PER_PACK_MS` per living creature of the pulled pack, clamped to `..._MIN_MS` .. `..._MAX_MS`.
    constexpr uint32 BOT_DUNGEON_ROAM_HORIZON_PER_PACK_MS = 5000;
    constexpr uint32 BOT_DUNGEON_ROAM_HORIZON_MIN_MS = 10000;
    constexpr uint32 BOT_DUNGEON_ROAM_HORIZON_MAX_MS = 30000;
    /// A point this near to a kill-first creature is a place to strike it from.
    constexpr float BOT_DUNGEON_SHORT_STAY_YD = 8.0f;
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

bool BotDungeonMgr::ClearOfUnengaged(Player* bot, Run const& run, float x, float y, float z, Creature*& outNearest,
    float& outMargin, float extraYd, bool roamFar, float roamExtraYd, std::vector<ObjectGuid> const* exclude) const
{
    outNearest = nullptr;
    outMargin = std::numeric_limits<float>::max();

    // `GetAttackDistance` is clamped by the core at 45 yd. The hold spot and the patrol gate look for a
    // patrol or wanderer further out (its path or wander area, not where it stands now, is what reaches the point);
    // a member's move only counts the roamers near enough to walk in while it stands there.
    float const stillSearch = 45.0f + BOT_DUNGEON_CLEAR_SPOT_MARGIN + extraYd;
    float const search = roamFar ? std::max(stillSearch, BOT_DUNGEON_ROAM_SEARCH_YARDS + extraYd + roamExtraYd) : stillSearch;

    struct Check
    {
        Player* Bot;
        Run const& PartyRun;
        std::vector<ObjectGuid> const* Exclude;
        float X, Y, SearchYd;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            // What cannot count is left out before the question whether it fights the bot.
            if (!creature || !creature->IsAlive() || std::find(PartyRun.Pack.begin(), PartyRun.Pack.end(), creature->GetGUID()) != PartyRun.Pack.end()
                || (Exclude && std::find(Exclude->begin(), Exclude->end(), creature->GetGUID()) != Exclude->end())
                || (creature->GetExactDist2d(X, Y) > SearchYd && !IsEncounterBoss(creature)))
                return false;
            BotWayRules::Bystander near;
            near.InCombat = creature->IsInCombat();
            near.Aggressive = creature->HasReactState(REACT_AGGRESSIVE);
            if (TempSummon const* const summon = creature->ToTempSummon())
                if (Unit const* const summoner = summon->GetSummonerUnit(); summoner && summoner->IsCreature())
                {
                    near.SummonedByCreature = true;
                    near.SummonerInCombat = summoner->IsInCombat();
                    near.SummonerHostile = summoner->IsHostileTo(Bot);
                }
            return BotWayRules::MayBeWoken(near) && WaitsHostile(Bot, creature, BotWayRules::WAKES_SOON_MS);
        }
    } check{ bot, run, exclude, x, y, search };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    // A boss's aggro radius adds its combat reach to the clamped attack distance (The Twin Fangs scale to 28 yd), so the
    // search reaches that much further for it.
    Cell::VisitAllObjects(x, y, bot->GetMap(), searcher, search + BOT_DUNGEON_BOSS_REACH_SEARCH_YD);

    // The patrol horizon is the expected rest of the fight, counted once per call.
    uint32 livingPack = 0;
    if (!roamFar)
        for (ObjectGuid const& guid : run.Pack)
            if (Creature* const member = ObjectAccessor::GetCreature(*bot, guid))
                if (member->IsAlive())
                    ++livingPack;
    uint32 const roamHorizonMs = std::clamp(BOT_DUNGEON_ROAM_HORIZON_PER_PACK_MS * livingPack,
        BOT_DUNGEON_ROAM_HORIZON_MIN_MS, BOT_DUNGEON_ROAM_HORIZON_MAX_MS);
    // Beside a creature the guide has killed first the member stays only until that one is dead, however large the pack is.
    Optional<bool> shortStay;
    auto const staysShortly = [&]
    {
        if (!shortStay)
        {
            shortStay = false;
            if (std::shared_ptr<BotInstanceController> const controller = sBotMgr->GetInstanceRegistry().FindForGroup(run.Group))
                for (uint32 const entry : controller->KillFirstEntries())
                {
                    std::list<Creature*> standing;
                    bot->GetCreatureListWithEntryInGrid(standing, entry, bot->GetExactDist2d(x, y) + BOT_DUNGEON_SHORT_STAY_YD);
                    if (std::ranges::any_of(standing, [&](Creature const* creature)
                        {
                            return creature->IsAlive() && creature->IsInCombat() && creature->GetExactDist2d(x, y) <= BOT_DUNGEON_SHORT_STAY_YD;
                        }))
                    {
                        shortStay = true;
                        break;
                    }
                }
        }
        return *shortStay;
    };

    bool clear = true;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        float margin = std::numeric_limits<float>::max();
        // An encounter's boss is tested in 3D against its aggro reach (the core's start-of-combat check measures the
        // distance with the height); the 6 yd height filter would drop a boss standing far below the spot's platform.
        bool const boss = IsEncounterBoss(creature);
        float const distance = boss ? creature->GetExactDist(x, y, z) : creature->GetExactDist2d(x, y);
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
                && (course.ReturnMs > roamHorizonMs || (course.ReturnMs > BOT_DUNGEON_ROAM_HORIZON_MIN_MS && staysShortly())))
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
    std::vector<std::array<float, 3>> const walked = candidates;

    // The head's own point is the last candidate: when every point the tank walked lies across a patrol's path from the
    // pack, the fight is held where the pack stands.
    size_t headIndex = candidates.size();
    bool atPack = false;
    if (head)
    {
        std::array<float, 3> const at{ head->GetPositionX(), head->GetPositionY(), head->GetPositionZ() };
        // The guide's tank stand: the pack's own point, else a free one beside it; no place the pack would be walked back to.
        atPack = BotPullApproachOrders::StandsAtPack(bot, run, head);
        if (atPack)
        {
            candidates.clear();
            headIndex = 0;
        }
        candidates.push_back(at);
    }

    // The pack is drawn from the head to the spot: a spot whose line from the head crosses a waypoint patrol's path
    // (within its aggro reach) opens the fight on the patrol's walk, or the patrol walks into the drawn pack there.
    std::vector<PatrolJoin> const patrols = BotPatrolOrders::DrawPatrols(bot, run, head);

    // In a keystone run the spot also keeps clear of the patrols that are no part of the pull for as long as the fight is
    // projected to last (`BotPatrolOrders::WatchOf`): not only of their aggro, but of the party's area damage reaching them.
    BotPatrolOrders::StandWatch watch;
    double killSec = -1.0;
    if (head && run.PullRoute.KeyLevel)
    {
        BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
        std::vector<Creature*> pack;
        for (ObjectGuid const& guid : run.Pack)
            if (Creature* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive())
                pack.push_back(creature);
        if (entry && entry.Controller() && !pack.empty())
            BotGatherCapacity::FitsBeside(*entry.Controller(), bot, run, {}, pack, killSec);
        watch = BotPatrolOrders::WatchOf(bot, head->GetPosition(), [&run](Creature const* creature)
            {
                return std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end();
            }, bot->GetExactDist2d(head) / std::max(1.0f, BotPaceOrders::FootSpeed(bot)), killSec);
    }
    std::vector<size_t> reachedIndex;   // the candidates clear but for a watched patrol, and the second it comes near each
    std::vector<float> reachedSec;
    Creature* watchedBy = nullptr;

    uint32 tried = 0;
    uint32 crossed = 0;
    Creature* crossedBy = nullptr;
    Creature* bestNearest = nullptr;
    float bestMargin = -std::numeric_limits<float>::max();
    size_t bestIndex = 0;
    bool found = false;
    auto const tests = [&](size_t i)
    {
        ++tried;
        Creature* nearest = nullptr;
        float margin = 0.0f;
        // A patrol's path or a wanderer's area counts with the party's spread round the spot - the members
        // stand off the tank's point, and a patrol walking past aggroes on them.
        bool clear = ClearOfUnengaged(bot, run, candidates[i][0], candidates[i][1], candidates[i][2], nearest, margin,
            0.0f, /*roamFar=*/true, BOT_DUNGEON_PARTY_SPREAD_YD);
        if (clear)
            if (Creature* const patrol = BotPatrolOrders::DrawCrossedBy(bot, head, patrols, candidates[i]))
            {
                clear = false;
                ++crossed;
                crossedBy = patrol;
            }
        if (clear)
            if (float const sec = BotPatrolOrders::ReachedAt(bot, watch, candidates[i][0], candidates[i][1], candidates[i][2], &watchedBy); sec >= 0.0f)
            {
                clear = false;
                reachedIndex.push_back(i);
                reachedSec.push_back(sec);
            }
        if (clear)
        {
            bestIndex = i;
            bestNearest = nearest;
            bestMargin = margin;
            found = true;
            return;
        }
        // None clear: the one with the widest margin is the spot.
        if (margin > bestMargin)
        {
            bestMargin = margin;
            bestNearest = nearest;
            bestIndex = i;
        }
    };
    for (size_t i = 0; i < candidates.size() && !found; ++i)
        tests(i);

    // Every point walked and the head's own lie near a patrol's walk: the nearest free point round the head. None: the
    // candidate the patrol comes near last.
    bool besideHead = false;
    if (!found && head && (atPack || (!watch.Walkers.empty() && !reachedIndex.empty())))
    {
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        uint32 tested = 0;
        Position spot;
        if (BotPullApproachOrders::ClearStandSpot(bot, run, { head->GetPosition() }, spot, tested, blocker, blockerMargin, HOLD_BESIDE_MIN_YD, &watch,
            BOT_DUNGEON_HOLD_SPOT_BACK_YD) && !BotPatrolOrders::DrawCrossedBy(bot, head, patrols, { spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ() }))
        {
            candidates.push_back({ spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ() });
            bestIndex = candidates.size() - 1;
            bestNearest = nullptr;
            besideHead = true;
            found = true;
        }
        else if (!reachedIndex.empty())
            bestIndex = reachedIndex[BotPatrolRules::PickStand(reachedSec)];
        tried += tested;
    }

    // No place at the pack is out of reach of a creature that waits and is no part of the pull: the pack comes to a place the tank walked, as any other.
    if (BotPullApproach::HoldsOnWalked(found, atPack, !reachedIndex.empty()))
        for (std::array<float, 3> const& at : walked)
        {
            candidates.push_back(at);
            tests(candidates.size() - 1);
            if (found)
                break;
        }

    // Every point walked lies in reach of such a creature: the nearest clear one round the tank.
    if (!found && reachedIndex.empty())
        if (Position spot; BotPullApproachOrders::WaitPlaceMoves(bot, run, bot->GetPosition(), spot)
            && !BotPatrolOrders::DrawCrossedBy(bot, head, patrols, { spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ() }))
        {
            candidates.push_back({ spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ() });
            bestIndex = candidates.size() - 1;
            bestNearest = nullptr;
            found = true;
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
        .UInt("patrols", uint32(patrols.size())).UInt("draw_crossed", crossed).Bool("at_head", head && !besideHead && bestIndex == headIndex)
        .Bool("beside_head", besideHead).UInt("watched", uint32(watch.Walkers.size())).UInt("patrol_reached", uint32(reachedIndex.size()))
        .Real("until_sec", watch.ToSec);
    if (watchedBy)
        row.UInt("watched_spawn", uint32(watchedBy->GetSpawnId())).Real("patrol_sec", *std::max_element(reachedSec.begin(), reachedSec.end()));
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

void BotDungeonMgr::HoldAnchor(Player* bot, bool movementOverridden)
{
    if (movementOverridden || bot->GetVictim())
        return;

    // A patrol that comes to the place it waits at finds the party there: it waits beside the walk.
    if (BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID()); entry && entry->Tank == bot->GetGUID() && entry->MapId == bot->GetMapId())
        if (BotInstanceController* const controller = entry.Controller(); controller && BotPatrolOrders::HoldsAside(*controller, bot, *entry, getMSTime()))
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

void BotDungeonMgr::Announce(Run const& run, char const* label, std::string text, uint8 priority, bool latest) const
{
    if (std::shared_ptr<BotInstanceController> const controller = sBotMgr->GetInstanceRegistry().FindForGroup(run.Group))
        controller->NoteAnnouncement(run.Group, label, std::move(text), priority, latest);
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
