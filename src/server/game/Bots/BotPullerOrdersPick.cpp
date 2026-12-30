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

#include "BotCrossOrders.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotDungeonMgrInternal.h"
#include "BotEncounter.h"
#include "BotEncounterBoss.h"
#include "BotGatherCapacity.h"
#include "BotGuideMgr.h"
#include "BotGuideWalkOrders.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotPerf.h"
#include "BotPullApproachOrders.h"
#include "BotPullerOrders.h"
#include "BotCarryOrders.h"
#include "BotRotationMgr.h"
#include "BotSteer.h"
#include "BotWakeGate.h"
#include "BotWayRules.h"

namespace
{
    /// A creature out of the puller's sight is on the walk's way while the puller stands within its harmful aura's
    /// radius plus this.
    constexpr float BOT_DUNGEON_HAZARD_AURA_WAY_YD = 5.0f;
    /// The engagement gate's rule, applied to a dungeon pack: the candidate plus
    /// how many of its neighbours the party takes on at once. Above this the
    /// cluster is left alone and the next-nearest eligible one is picked, which
    /// is what stops the puller from opening on a whole room.
    /// The cap bounds the pack a pull **commits** to - the nearest `MaxPackSize`
    /// creatures of the cluster - and never refuses the pull: with
    /// `Bot.Dungeon.PackRadius = 12` a boss's whole room is one cluster, so a
    /// refusal at a small cap would skip every room and no boss would be reached.
    /// Passing over a dense cluster is the density gate's business.
    /// How far around a head (a guide target, or the head `PickNextPack` chose,
    /// whatever its distance from the puller) the pack pool is gathered, for the
    /// creatures its one assistance hop can reach (`PackRadius` + the core's
    /// `CreatureFamilyAssistanceRadius`, with room to spare).
    constexpr float BOT_DUNGEON_LINK_POOL_YARDS = 40.0f;
    /// The density-paced pull - the reference mine's own pull
    /// segmentation (`Voidspark`'s `State_Idle.cpp`: `pack_clear_0c =
    /// fightable_attackers_count() < 3 && near_real_hostiles_0c < 4 &&
    /// hp_pct() > 35`). The three caps of the one gate both pull paths ask
    /// (`BotPullDensity`):
    ///
    ///   * `BOT_DUNGEON_PULL_MAX_ENGAGED` - how many fightable creatures may
    ///     already be *fighting the party* before the run stops opening new pulls
    ///     (the reference's own 3). This is the half the room skip never had: a
    ///     party already busy with three things does not open on a fourth,
    ///     whatever the room's size.
    ///   * `BOT_DUNGEON_PULL_MAX_NEARBY` - how many *un-engaged* fightable
    ///     hostiles may stand within `Bot.Dungeon.PackRadius` of the candidate
    ///     (the cluster the pull drags in) before it is passed over as too dense.
    ///     Pack sizes 7-11 are the honest trash clusters and the boss rooms
    ///     (Randolph Moloch's room is 7, Hogger's 6), 13-14 the blobs a run should
    ///     not open on. 12 is the top of that honest range.
    /// How close the end of the puller's path has to come to a
    /// candidate, beyond its melee range, for the candidate to count as one the
    /// puller can walk to. The pathfinder returns a partial path
    /// (`PATHFIND_INCOMPLETE`) to a creature off the mesh; a Stone Sleeper on
    /// Shadowfang Keep's courtyard wall (z 100 over a courtyard at z 80) was
    /// picked that way, and the puller chased the partial path for the whole
    /// `Bot.Dungeon.PullTimeoutSeconds` through the courtyard's packs.
    constexpr float BOT_DUNGEON_PULL_REACH_YARDS = 5.0f;
    /// A partial path's last segment that climbs or drops more than this, and more than twice its length on
    /// the ground, is not a walk: it is the end point Detour appends at the destination's own height (see
    /// `PullPointReach`).
    constexpr float BOT_DUNGEON_PULL_SNAP_CLIMB_YARDS = 2.5f;
    /// How long a patrol's verdict (every node of its waypoint path reached from the puller) is kept, and how
    /// far the puller may move from where it was asked before it is asked again. Door states change during a run (the
    /// Courtyard Door opens when Baron Ashbury dies), so the verdict is short-lived.
    constexpr uint32 BOT_DUNGEON_PATROL_REACH_MS = 10000;
    constexpr float BOT_DUNGEON_PATROL_REACH_MOVED_YARDS = 15.0f;
    /// How far beyond a creature's own aggro radius
    /// (`Creature::GetAttackDistance`) the puller's path counts as passing it -
    /// the party walks a few yards to either side of the puller's line - and how
    /// far above or below the path it may stand. A creature the path passes this
    /// close to, in its line of sight, before the path reaches the pack's own
    /// aggro radius, is pulled first.
    constexpr float BOT_DUNGEON_PATH_AGGRO_MARGIN = 5.0f;
    constexpr float BOT_DUNGEON_PATH_AGGRO_HEIGHT = 6.0f;
    /// How long `PickNextPack` reuses a head's path answer while the puller has not moved
    /// (`BOT_DUNGEON_HEAD_REACH_STILL_YARDS`) and the head has moved no farther than a walk covers in that time
    /// (`BOT_DUNGEON_HEAD_REACH_HEAD_MOVED_YARDS`), and how many answers a run keeps before the stale ones are dropped.
    constexpr uint32 BOT_DUNGEON_HEAD_REACH_MS = 500;
    constexpr float BOT_DUNGEON_HEAD_REACH_STILL_YARDS = 0.5f;
    constexpr float BOT_DUNGEON_HEAD_REACH_HEAD_MOVED_YARDS = 2.0f;
    constexpr std::size_t BOT_DUNGEON_HEAD_REACH_KEEP = 128;
    /// The margin past `BOT_DUNGEON_BOSS_PULL_TRASH_RANGE` the near-boss gather adds for the combat reaches.
    constexpr float BOT_DUNGEON_NEAR_BOSS_GATHER_SLACK_YD = 50.0f;
    /// A creature within an un-engaged encounter boss's aggro distance plus this is pulled by a ranged taunt, not walked to:
    /// the tank's melee spot and the party's spread round it would reach the boss.
    constexpr float BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD = 15.0f;
    /// A creature out of the puller's sight this far or more below its feet is under the floor's edge: the ranged pull's
    /// sight point reaches it.
    constexpr float BOT_DUNGEON_RANGED_PULL_BELOW_YD = 2.5f;
    /// How many times one pick may move to the group its path passes
    /// before the candidate is given up for this tick.
    constexpr uint32 BOT_DUNGEON_PATH_HOPS = 3;

    /// The per-reason key a pull refusal is counted under (the density gate's three caps, by its own words).
    char const* PullRefusalKey(std::string const& why)
    {
        if (why.find("% health") != std::string::npos)
            return "puller_health";
        if (why.find("already fighting") != std::string::npos)
            return "max_engaged";
        if (why.find("un-engaged") != std::string::npos)
            return "max_nearby";
        return "other";
    }

    /// The pull's reach test - whether the puller's own path (the core's `PathGenerator`, the one a
    /// movement generator walks) ends within \a reachYards of a point. `Snapped` is a partial path whose end point is
    /// not a walk: when the last polygon of a `PATHFIND_INCOMPLETE` corridor lies under (or over) the destination,
    /// Detour's closest point on that polygon's boundary is the destination itself, height included, so the path's last
    /// segment rises straight to the creature (Shadowfang Keep: from the step-14 floor at z 100 to a Dark Creeper on
    /// waypoint path 29684800 at z 141.6, and from the stair landing at z 113.1 to five of its nodes at z 145-150; the
    /// bot-side drop in `BotAI::DropUnreachableUnengaged` calls the same paths unreachable). The end is then judged where
    /// that segment starts. `DoorCut` is a path the closed-door cut ends before a door.
    enum class PullReach { Yes, NoPath, Short, Snapped, DoorCut, Patrol };

    char const* PullReachKey(PullReach reach)
    {
        switch (reach)
        {
            case PullReach::NoPath: return "no_path";
            case PullReach::Short: return "path_short";
            case PullReach::Snapped: return "end_snapped";
            case PullReach::DoorCut: return "door_cut";
            case PullReach::Patrol: return "patrol_unreachable";
            default: return "reached";
        }
    }

    PullReach PullPointReach(Player* bot, float x, float y, float z, float reachYards, Movement::PointsArray* outPoints)
    {
        PathGenerator path(bot);
        bool reachable = path.CalculatePath(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), x, y, z);
        PathType const type = path.GetPathType();
        if (reachable)
            reachable = !(type & (PATHFIND_NOPATH | PATHFIND_BLANK));
        if (!reachable)
            return PullReach::NoPath;
        if (path.GetDoorCut().Cut)
            return PullReach::DoorCut;

        Movement::PointsArray const& points = path.GetPath();
        if (outPoints)
            *outPoints = points;
        if (points.empty())
            return PullReach::Yes;

        G3D::Vector3 end = points.back();
        bool snapped = false;
        if ((type & PATHFIND_INCOMPLETE) && points.size() >= 2)
        {
            G3D::Vector3 const& before = points[points.size() - 2];
            float const climb = std::fabs(end.z - before.z);
            float const ground = std::hypot(end.x - before.x, end.y - before.y);
            if (climb > BOT_DUNGEON_PULL_SNAP_CLIMB_YARDS && climb > 2.0f * ground)
            {
                end = before;
                snapped = true;
            }
        }

        float const dx = end.x - x;
        float const dy = end.y - y;
        float const dz = end.z - z;
        if (dx * dx + dy * dy + dz * dz <= reachYards * reachYards)
            return PullReach::Yes;
        return snapped ? PullReach::Snapped : PullReach::Short;
    }

    /// Collects the encounter bosses alive and out of combat in the visited cells, whatever their phase (the
    /// per-candidate test applies the phase).
    struct UnengagedBossGather
    {
        std::vector<Creature*>& Out;

        void Visit(CreatureMapType& m)
        {
            for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
            {
                Creature* const creature = itr->GetSource();
                if (creature->IsAlive() && !creature->IsInCombat() && IsEncounterBoss(creature))
                    Out.push_back(creature);
            }
        }

        template<class NotInterested>
        void Visit(GridRefManager<NotInterested>&) { }
    };

    // The reach test a pull head faces, asked by `PickNextPack`'s heads and `PickGuideTarget`: the pull path's
    // end within melee range (plus `BOT_DUNGEON_PULL_REACH_YARDS`), then \a patrolOk (`PatrolReachable`).
    template <typename PatrolFn>
    PullReach HeadReach(Player* bot, Creature* creature, Movement::PointsArray* points, PatrolFn&& patrolOk)
    {
        PullReach const reach = PullPointReach(bot, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(),
            bot->GetMeleeRange(creature) + BOT_DUNGEON_PULL_REACH_YARDS, points);
        if (reach != PullReach::Yes)
            return reach;
        return patrolOk(creature) ? PullReach::Yes : PullReach::Patrol;
    }
    /// The patrol gate's wait (case a): the pull commits on the planned pack once the patrol walks away with
    /// an estimated walk back into reach of at least this plus `..._PER_MEMBER_MS` per pack member; the wait is capped.
    constexpr uint32 BOT_DUNGEON_PATROL_WAIT_RETURN_MS = 15000;
    constexpr uint32 BOT_DUNGEON_PATROL_WAIT_PER_MEMBER_MS = 5000;
    constexpr uint32 BOT_DUNGEON_PATROL_WAIT_MAX_MS = 30000;
    /// How often the gate re-evaluates while it waits, and the spacing of the tank's walk samples (case b).
    constexpr uint32 BOT_DUNGEON_PATROL_WAIT_EVAL_MS = 500;
    /// How near each other the creatures of one patrol walk.
    constexpr float BOT_DUNGEON_PATROL_BESIDE_YD = 15.0f;
    constexpr float BOT_DUNGEON_PATROL_WALK_STEP_YD = 5.0f;

    /// The creatures a pull on \a head draws in - the pack the pull
    /// commits to. The head and the creatures of \a pool within \a packRadius of
    /// it and in its line of sight (the cluster the party fights directly; a
    /// creature behind a wall, such as a prisoner in its cell, is not drawn into
    /// the fight by the head's), then **one hop** of assistance
    /// from them by the core's own rule, plus their `creature_formations` members.
    /// A creature that enters a fight calls the creatures `AnyAssistCreatureInRangeCheck`
    /// accepts (`Creature::CallAssistance`): within `CreatureFamilyAssistanceRadius`
    /// (exact 3D distance, no combat reach), in the caller's line of sight, of the
    /// caller's own faction (`Creature::CanAssistTo` with checkfaction - the faction
    /// id, not `IsFriendlyTo`) and aggressive. `AssistDelayEvent` sets
    /// `SetNoCallAssistance` on every assistant, so an assistant calls nobody in
    /// turn: the chain is one hop long, and a transitive closure committed pulls to
    /// creatures the core never brings. Head first, then nearest to \a bot;
    /// \a maxPack > 0 still trims it.
    std::vector<ObjectGuid> LinkedPack(Player* bot, Creature* head, std::vector<Unit*> const& pool, float packRadius,
        uint32 maxPack)
    {
        float const assist = sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS);

        std::vector<Creature*> members{ head };
        std::set<Creature*> in{ head };
        for (Unit* unit : pool)
            if (Creature* const creature = unit ? unit->ToCreature() : nullptr)
                if (!in.count(creature) && head->IsWithinDist(creature, packRadius) && head->IsWithinLOSInMap(creature))
                {
                    members.push_back(creature);
                    in.insert(creature);
                }

        // One hop: only the cluster's own creatures call; what they bring in does not.
        size_t const callers = members.size();
        for (size_t i = 0; i < callers; ++i)
        {
            Creature* const caller = members[i];
            for (Unit* unit : pool)
            {
                Creature* const creature = unit ? unit->ToCreature() : nullptr;
                if (!creature || in.count(creature))
                    continue;

                bool const assists = assist > 0.0f && caller->CallsOthers() && creature->GetFaction() == caller->GetFaction()
                    && creature->HasReactState(REACT_AGGRESSIVE) && !creature->IsCivilian()
                    && caller->IsWithinDist(creature, assist, true, false, false) && caller->IsWithinLOSInMap(creature);
                bool const formation = caller->GetFormation() && caller->GetFormation() == creature->GetFormation();
                if (assists || formation)
                {
                    members.push_back(creature);
                    in.insert(creature);
                }
            }
        }

        std::sort(members.begin() + 1, members.end(), [bot](Creature const* left, Creature const* right)
        {
            return bot->GetDistance(left) < bot->GetDistance(right);
        });

        std::vector<ObjectGuid> pack;
        for (Creature const* member : members)
        {
            if (maxPack && pack.size() >= maxPack)
                break;
            pack.push_back(member->GetGUID());
        }

        return pack;
    }
}


BotPullerOrders::PullDensity BotPullerOrders::MeasurePullDensity(Player* bot, Run const& run)
{
    PullDensity density;
    density.MaxEngaged = uint32(std::max(0, sBotConfig->Dungeon.PullMaxEngaged));
    density.MaxNearby = uint32(std::max(0, sBotConfig->Dungeon.PullMaxNearby));
    density.MinHealthPct = std::max(0.0f, sBotConfig->Dungeon.PullMinHealthPct);
    density.Radius = std::max(0.0f, sBotConfig->Dungeon.PackRadius);
    density.HealthPct = bot->GetHealthPct();

    // Live engagement: what is *already* fighting the party, read from the
    // attackers the core itself tracks (`Unit::getAttackers`), so "engaged" means
    // exactly what the combat code means by it and cannot drift from the fight.
    // Counted per creature, not per attacking member: three members hitting one
    // mob is one attacker, not three.
    auto count = [&density, &run](Player* member)
    {
        if (!member)
            return;

        for (Unit* attacker : member->getAttackers())
        {
            Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
            if (!IsFightableHostile(member, creature) || run.Pull.Leftover.count(creature->GetGUID()))
                continue;

            if (density.EngagedGuids.insert(creature->GetGUID()).second)
                ++density.Engaged;
        }
    };

    Group* const group = bot->GetGroup();
    if (!group)
    {
        count(bot);
        return density;
    }

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;

        count(member);
    }

    return density;
}

std::string BotPullDensity::Refusal(Player* bot, Creature const* candidate) const
{
    if (!candidate)
        return std::string();

    // The candidate that is *already* in the party's fight is not an addition:
    // the run is committed to it by the assist whatever the puller decides, so
    // the gate opens on it. The caps below pace *new* engagement, which is what
    // a dungeon run has to avoid adding to a fight it is already in. (Without this a
    // dungeon whose entrance blob aggros the party on sight passes over every
    // candidate as "already fighting the party".)
    if (EngagedGuids.count(candidate->GetGUID()) != 0)
        return std::string();

    ++Refused;

    switch (BotDungeonPackMath::PullGateBeforeNearby(MinHealthPct, HealthPct, MaxEngaged, Engaged, MaxNearby, Radius))
    {
        case BotDungeonPackMath::PullGate::Health:
            return Trinity::StringFormat("the run's puller is at {:.0f}% health, under Bot.Dungeon.PullMinHealthPct = {:.0f} (the pull opens once it has healed)",
                HealthPct, MinHealthPct);
        case BotDungeonPackMath::PullGate::Engaged:
            return Trinity::StringFormat("{} creature(s) are already fighting the party, at Bot.Dungeon.PullMaxEngaged = {} (the pull opens once they are down)",
                Engaged, MaxEngaged);
        case BotDungeonPackMath::PullGate::Open:
            return std::string();
        case BotDungeonPackMath::PullGate::CountNearby:
            break;
    }

    // The density: the *un-engaged* hostiles that would join this pull, within
    // the pull's own reach (`Bot.Dungeon.PackRadius` - the cluster the pull drags
    // in). The candidate is one of them (it cannot be engaged yet: the pull has
    // not opened), which is what makes the count comparable with the cluster
    // sizes of a room.
    struct AroundCheck
    {
        Player* Bot;
        float X;
        float Y;
        float RadiusSq;
        std::set<ObjectGuid> const* Engaged;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || !IsFightableHostile(Bot, creature) || Engaged->count(creature->GetGUID()) != 0)
                return false;

            return BotDungeonPackMath::InRadius2D(creature->GetPositionX(), creature->GetPositionY(), X, Y, RadiusSq);
        }
    } check{ bot, candidate->GetPositionX(), candidate->GetPositionY(), Radius * Radius, &EngagedGuids };

    std::vector<Unit*> nearby;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), nearby, check);
    Cell::VisitAllObjects(candidate->GetPositionX(), candidate->GetPositionY(), bot->GetMap(), searcher, Radius);

    uint32 const hostiles = uint32(nearby.size());
    if (hostiles > MaxNearby)
        return Trinity::StringFormat("{} un-engaged hostile(s) stand within {:.0f} yd of it, over Bot.Dungeon.PullMaxNearby = {}",
            hostiles, Radius, MaxNearby);

    return std::string();
}

void BotPullerOrders::LogPullRefusal(Player* bot, Creature const* creature, std::string const& why)
{
    if (!creature)
        return;

    // A refusal writes no row of its own (it fires per candidate per tick); it is counted per reason on the
    // bot's run and the counts go on the next `Group.pull.pull` row (`refused`).
    if (BotRunRef const run = BotRunRef::OfBot(bot->GetGUID()))
        ++PartyOf(*run.Controller(), *run).PullRefused[PullRefusalKey(why)];
}

Creature* BotPullerOrders::PickNextPack(BotInstanceController& controller, Player* bot, Run& run, PullDensity const& density,
    std::vector<ObjectGuid>& outPack, float range, bool onTheWay, uint32* densityRefused, bool engagedOnly,
    std::vector<uint64> const* onlySpawns)
{
    Party& party = PartyOf(controller, run);
    BotPerf::Scope const perfScope(BotPerf::Id::DungeonPickNextPack);
    if (range <= 0.0f)
        return nullptr;

    float const packRadius = std::max(0.0f, sBotConfig->Dungeon.PackRadius);
    uint32 const maxPack = uint32(std::max(0, sBotConfig->Dungeon.MaxPackSize));

    // Where the pull is searched from: a human in the party is the centre of it -
    // the puller must not drag the party away from her - and otherwise it is the
    // puller itself, which is where the party has gathered. The walk's own
    // search (`onTheWay`) is always the puller's: it is the puller that walks
    // into whatever stands on the way.
    float searchX = bot->GetPositionX();
    float searchY = bot->GetPositionY();

    if (Group* const group = onTheWay ? nullptr : bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (member && member != bot && member->IsInWorld() && member->GetMapId() == run.MapId && IsRealPlayer(member))
            {
                searchX = member->GetPositionX();
                searchY = member->GetPositionY();
                break;
            }
        }

    // Every fightable creature of the instance around the search point. The scan
    // is the quest layer's own (a `UnitListSearcher` over the map's cells), so
    // "what is around" means the same thing in both places.
    struct PackCandidateCheck
    {
        Player* Bot;
        float X;
        float Y;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || !IsFightableHostile(Bot, creature))
                return false;

            return BotDungeonPackMath::InRadius2D(creature->GetPositionX(), creature->GetPositionY(), X, Y, RadiusSq);
        }
    } check{ bot, searchX, searchY, range * range };

    std::vector<Unit*> candidates;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), candidates, check);
    Cell::VisitAllObjects(searchX, searchY, bot->GetMap(), searcher, range);

    // On the walk, only what the puller can *see* is on the
    // way - the creature that aggros on a party walking past it. A prisoner
    // behind its cell wall is not, and neither joins a pack nor heads one.
    // A creature out of sight whose own harmful aura covers the ground round the puller (a periodic-trigger aura,
    // BotHazard::GetCreatureHazardRadius) is on the way too: the hazard layer steps the puller back out of that ground
    // every time the walk leads it in, and only its death clears the way.
    // A creature out of sight that stands below the puller's floor (in a pit under a ledge the walk passes) is kept
    // aside: when nothing in sight is left on the way, the ranged pull taunts it from a point that sees it.
    std::vector<Unit*> belowSight;
    if (onTheWay)
        candidates.erase(std::remove_if(candidates.begin(), candidates.end(),
            [bot, &belowSight](Unit* unit)
            {
                if (bot->IsWithinLOSInMap(unit))
                    return false;
                Creature* const creature = unit->ToCreature();
                float radius = 0.0f;
                bool const drop = !creature || !BotHazard::GetCreatureHazardRadius(creature, radius)
                    || bot->GetExactDist2d(creature) > radius + BOT_DUNGEON_HAZARD_AURA_WAY_YD;
                if (drop && creature && !creature->IsInCombat() && creature->HasReactState(REACT_AGGRESSIVE)
                    && creature->GetPositionZ() < bot->GetPositionZ() - BOT_DUNGEON_RANGED_PULL_BELOW_YD)
                    belowSight.push_back(unit);
                return drop;
            }), candidates.end());

    // A creature the puller dropped as unreachable and never engaged is neither a head, a pack member nor
    // the first on a path (a patrol on the way was picked and given up ten times in a second).
    candidates.erase(std::remove_if(candidates.begin(), candidates.end(),
        [bot](Unit const* unit) { return BotAI::HoldsUnreachable(bot, unit->GetGUID()); }), candidates.end());

    // The cluster a candidate is the head of: the fightable creatures standing
    // within `Bot.Dungeon.PackRadius`. The pack is what the pull actually draws
    // in: `Bot.Dungeon.MaxPackSize` now *bounds* the members this pull commits to
    // (nearest first) rather than refusing the pull, and the pass-over decision is
    // the density gate's (`PullDensity`), taken per candidate below.
    uint32 const probes = uint32(std::max(0, sBotConfig->Dungeon.PackProbes));

    // Nearest first: the pull is the closest eligible pack the puller can
    // actually walk to, so the near candidates are the ones worth probing.
    std::sort(candidates.begin(), candidates.end(), [searchX, searchY](Unit const* left, Unit const* right)
    {
        auto const distanceSq = [searchX, searchY](Unit const* unit)
        {
            float const dx = unit->GetPositionX() - searchX;
            float const dy = unit->GetPositionY() - searchY;
            return dx * dx + dy * dy;
        };
        return distanceSq(left) < distanceSq(right);
    });

    // The pack a pull commits to (`LinkedPack`): the head, the fightable creatures
    // within `Bot.Dungeon.PackRadius` of it and the ones they call to their side.
    // The pool is gathered around the *head* (`BOT_DUNGEON_LINK_POOL_YARDS`, the
    // way `CollectPackAround` does), not taken from the head candidates: the
    // candidates are limited to the pull range of the puller (and, on the walk, to
    // its line of sight), and a head at that range's edge has its assistants
    // behind it, beyond it. A creature the puller holds as unreachable is not in
    // the pool, and a creature of `party.PullSkip` joins only while it is in combat
    // with a party member. `Bot.Dungeon.MaxPackSize` > 0 trims the pack (it never
    // refuses the pull - a boss's room is one cluster by construction); 0, the
    // default, keeps it whole.
    float const linkPoolRadius = std::max(packRadius, BOT_DUNGEON_LINK_POOL_YARDS);
    auto const skipFiltered = [&](std::vector<Unit*>& pool, Creature* head)
    {
        if (!onTheWay || party.PullSkip.empty())
            return;

        pool.erase(std::remove_if(pool.begin(), pool.end(), [&](Unit* other)
        {
            if (other == head || !party.PullSkip.count(other->GetGUID()))
                return false;
            if (Group* const group = bot->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (other->IsInCombatWith(reference.GetSource()))
                        return false;
            return true;
        }), pool.end());
    };
    auto const headPool = [&](Creature* head)
    {
        PackCandidateCheck const around{ bot, head->GetPositionX(), head->GetPositionY(), linkPoolRadius * linkPoolRadius };
        std::vector<Unit*> pool;
        Trinity::UnitListSearcher poolSearcher(bot->GetPhaseShift(), pool, around);
        Cell::VisitAllObjects(head->GetPositionX(), head->GetPositionY(), bot->GetMap(), poolSearcher, linkPoolRadius);
        pool.erase(std::remove_if(pool.begin(), pool.end(),
            [bot](Unit const* unit) { return BotAI::HoldsUnreachable(bot, unit->GetGUID()); }), pool.end());
        skipFiltered(pool, head);
        // A run with a pull route leaves the spawns off it out of the pack: they are walked past.
        pool.erase(std::remove_if(pool.begin(), pool.end(),
            [&](Unit* unit) { return unit != head && RouteWalksPast(bot, run, unit->ToCreature()); }), pool.end());
        return pool;
    };
    auto const packOf = [&](Creature* head)
    {
        return LinkedPack(bot, head, headPool(head), packRadius, maxPack);
    };

    // The puller has to be able to *walk* to it. A flat distance does not answer
    // that (the floor above the entrance is a dozen yards away and twenty-three
    // up), so the core's own pathfinder is asked - the same `PathGenerator` a
    // movement generator walks - and a pack no path reaches is passed over like a
    // pack the gate refuses. A path *reaches* the creature when it ends
    // within melee range of it (plus `BOT_DUNGEON_PULL_REACH_YARDS`); a partial
    // path that stops short - a creature on a wall or a floor the mesh does not
    // join - is not one the puller can close on, and walking it only drags the
    // party through whatever lies under it.
    // The path's end is judged where the walk ends (`PullPointReach`: a partial path's appended end at the
    // creature's own height is not), and a creature that walks a waypoint path is reachable only when every node of
    // that path is (`PatrolReachable`).
    // The path test is asked of the same heads tick after tick while the puller stands: an answer is reused for
    // `BOT_DUNGEON_HEAD_REACH_MS` while the puller has not moved and the head has moved at most a walk's distance
    // (`Run::HeadReachCache`).
    uint32 const reachNow = getMSTime();
    auto const reaches = [bot, &run, &party, &controller, reachNow](Creature* creature, Movement::PointsArray& points)
    {
        BotPerf::Scope const reachScope(BotPerf::Id::DungeonHeadReach);
        float const reachYards = bot->GetMeleeRange(creature) + BOT_DUNGEON_PULL_REACH_YARDS;
        auto const within = [](float ax, float ay, float az, float bx, float by, float bz, float yards)
        {
            float const dx = ax - bx;
            float const dy = ay - by;
            float const dz = az - bz;
            return dx * dx + dy * dy + dz * dz <= yards * yards;
        };

        PullReach reach;
        Party::HeadReachEntry* const cached = [&]() -> Party::HeadReachEntry*
        {
            auto const found = party.HeadReachCache.find(creature->GetGUID());
            if (found == party.HeadReachCache.end())
                return nullptr;
            Party::HeadReachEntry& entry = found->second;
            if (!entry.Ms || getMSTimeDiff(entry.Ms, reachNow) >= BOT_DUNGEON_HEAD_REACH_MS || entry.ReachYards != reachYards)
                return nullptr;
            if (!within(entry.BotX, entry.BotY, entry.BotZ, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
                BOT_DUNGEON_HEAD_REACH_STILL_YARDS))
            {
                BotPerf::CountCall(BotPerf::Id::DungeonHeadReachMoved, true);
                return nullptr;
            }
            if (!within(entry.HeadX, entry.HeadY, entry.HeadZ, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(),
                BOT_DUNGEON_HEAD_REACH_HEAD_MOVED_YARDS))
            {
                BotPerf::CountCall(BotPerf::Id::DungeonHeadReachMoved, false);
                return nullptr;
            }
            return &entry;
        }();

        if (cached)
        {
            BotPerf::CountActed(BotPerf::Id::DungeonHeadReach);
            reach = PullReach(cached->Reach);
            points.clear();
            points.reserve(cached->Points.size() / 3);
            for (std::size_t i = 0; i + 2 < cached->Points.size(); i += 3)
                points.emplace_back(cached->Points[i], cached->Points[i + 1], cached->Points[i + 2]);
        }
        else
        {
            reach = PullPointReach(bot, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), reachYards, &points);

            if (party.HeadReachCache.size() >= BOT_DUNGEON_HEAD_REACH_KEEP)
                for (auto it = party.HeadReachCache.begin(); it != party.HeadReachCache.end();)
                    it = getMSTimeDiff(it->second.Ms, reachNow) >= BOT_DUNGEON_HEAD_REACH_MS ? party.HeadReachCache.erase(it) : std::next(it);

            Party::HeadReachEntry& entry = party.HeadReachCache[creature->GetGUID()];
            entry.Ms = reachNow ? reachNow : 1;
            entry.BotX = bot->GetPositionX();
            entry.BotY = bot->GetPositionY();
            entry.BotZ = bot->GetPositionZ();
            entry.HeadX = creature->GetPositionX();
            entry.HeadY = creature->GetPositionY();
            entry.HeadZ = creature->GetPositionZ();
            entry.ReachYards = reachYards;
            entry.Reach = uint8(reach);
            entry.Points.clear();
            entry.Points.reserve(points.size() * 3);
            for (G3D::Vector3 const& point : points)
            {
                entry.Points.push_back(point.x);
                entry.Points.push_back(point.y);
                entry.Points.push_back(point.z);
            }
        }

        if (reach != PullReach::Yes)
            return reach;
        return PatrolReachable(controller, bot, run, creature) ? PullReach::Yes : PullReach::Patrol;
    };

    // The encounter bosses alive and out of combat round the search point, gathered on the first near-boss test
    // and asked for every candidate (the candidates stand within \a range of the search point).
    std::optional<std::vector<Creature*>> unengagedBosses;
    auto const nearUnengagedBoss = [&](Creature* creature)
    {
        if (!unengagedBosses)
        {
            BotPerf::Scope const gatherScope(BotPerf::Id::DungeonNearBossGather);
            unengagedBosses.emplace();
            UnengagedBossGather gather{ *unengagedBosses };
            Cell::VisitGridObjects(searchX, searchY, bot->GetMap(), gather,
                range + BOT_DUNGEON_BOSS_PULL_TRASH_RANGE + BOT_DUNGEON_NEAR_BOSS_GATHER_SLACK_YD);
        }
        return NearUnengagedBossAmong(bot, creature, *unengagedBosses);
    };

    // The group the puller's path passes before it reaches the pack.
    // The puller walks the path with the party behind it, so a creature whose
    // aggro radius (`Creature::GetAttackDistance`, plus
    // `BOT_DUNGEON_PATH_AGGRO_MARGIN` for the party's spread) the path enters, in
    // its line of sight, joins the fight on the way - the chain pull a far pick makes in the
    // Shadowfang Keep courtyard. The path is measured
    // up to the point where it enters the head's own aggro radius: past it the
    // head is already coming. The first such creature along the path is returned.
    auto const firstOnPath = [&](Creature* head, std::vector<ObjectGuid> const& pack,
        Movement::PointsArray const& points, std::set<ObjectGuid> const& visited) -> Creature*
    {
        if (points.size() < 2)
            return nullptr;

        float const headReach = head->GetAttackDistance(bot) + BOT_DUNGEON_PATH_AGGRO_MARGIN;

        // The path's length up to where it enters the head's aggro radius.
        float stopAlong = 0.0f;
        {
            float along = 0.0f;
            stopAlong = -1.0f;
            for (size_t i = 0; i + 1 < points.size(); ++i)
            {
                G3D::Vector3 const& a = points[i];
                G3D::Vector3 const& b = points[i + 1];
                if (head->GetExactDist(a.x, a.y, a.z) <= headReach)
                {
                    stopAlong = along;
                    break;
                }
                along += (b - a).length();
            }
            if (stopAlong < 0.0f)
                stopAlong = along;
        }

        Creature* best = nullptr;
        float bestAlong = stopAlong;

        for (Unit* unit : candidates)
        {
            Creature* const other = unit->ToCreature();
            if (!other || other == head || visited.count(other->GetGUID()) || run.Pull.Leftover.count(other->GetGUID())
                || std::find(pack.begin(), pack.end(), other->GetGUID()) != pack.end()
                || density.EngagedGuids.count(other->GetGUID()) || !other->HasReactState(REACT_AGGRESSIVE)
                || RouteWalksPast(bot, run, other))
                continue;

            float const aggro = other->GetAttackDistance(bot) + BOT_DUNGEON_PATH_AGGRO_MARGIN;
            float const ox = other->GetPositionX();
            float const oy = other->GetPositionY();
            float const oz = other->GetPositionZ();

            float along = 0.0f;
            for (size_t i = 0; i + 1 < points.size() && along < bestAlong; ++i)
            {
                G3D::Vector3 const& a = points[i];
                G3D::Vector3 const& b = points[i + 1];
                float const dx = b.x - a.x;
                float const dy = b.y - a.y;
                float const lenSq = dx * dx + dy * dy;
                float const t = lenSq > 0.0f ? std::clamp(((ox - a.x) * dx + (oy - a.y) * dy) / lenSq, 0.0f, 1.0f) : 0.0f;
                float const px = a.x + t * dx;
                float const py = a.y + t * dy;
                float const pz = a.z + t * (b.z - a.z);
                float const segment = (b - a).length();

                if (std::hypot(ox - px, oy - py) <= aggro && std::fabs(oz - pz) <= BOT_DUNGEON_PATH_AGGRO_HEIGHT
                    && other->IsWithinLOS(px, py, pz + 2.0f))
                {
                    float const at = along + t * segment;
                    if (at < bestAlong)
                    {
                        best = other;
                        bestAlong = at;
                    }
                    break;
                }

                along += segment;
            }
        }

        return best;
    };

    // A creature named by a later Kill step of the run's guide, whose aggro radius (plus margin) does not
    // reach the puller. Asked of every candidate and of every creature the path substitutes for it (`firstOnPath`).
    auto const laterStepKill = [&](Creature* creature) -> bool
    {
        return run.Guided && run.Guide
            && creature->GetExactDist2d(bot) > creature->GetAttackDistance(bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN
            && std::any_of(run.Guide->Steps.begin(), run.Guide->Steps.end(), [&](BotGuideStep const& step)
                {
                    return step.Action == BotGuideAction::Kill && step.Order > run.Walk.GuideOrder
                        && (step.NpcId ? step.NpcId == creature->GetEntry() : (!step.NpcName.empty() && step.NpcName == creature->GetName()));
                });
    };

    uint32 probed = 0;
    for (Unit* unit : candidates)
    {
        Creature* creature = unit->ToCreature();
        if (!creature)
            continue;

        // With the party's fight still on (`UpdatePuller`'s engaged
        // pick) the next pull is one of the creatures already fighting it.
        if (engagedOnly && !density.EngagedGuids.count(creature->GetGUID()))
            continue;

        // The rest of the pack before dies at the members' hands: it is no head.
        if (run.Pull.Leftover.count(creature->GetGUID()))
            continue;

        // A walk-clear pack given up on this guide step is not
        // a head again.
        if (onTheWay && party.PullSkip.count(creature->GetGUID()))
            continue;

        // The route pick asks for the heads of one route pull only.
        if (onlySpawns && std::find(onlySpawns->begin(), onlySpawns->end(), creature->GetSpawnId()) == onlySpawns->end())
            continue;

        // A run with a pull route walks past the spawns off it (the fight already on is not filtered).
        if (!engagedOnly && RouteWalksPast(bot, run, creature))
        {
            ++party.PullRefused["route_skip"];
            continue;
        }

        BotPerf::Scope refusalScope(BotPerf::Id::DungeonPickRefusals);
        // A later guide step's kill target (Baron Silverlaine, step 7 of Shadowfang Keep, 28-31 yd from
        // the step-6 point) heads no walk-clear or proximity pull while its aggro radius does not reach the
        // puller: it is in sight, not on the way, and the guide takes the party to it in its own order (the
        // guide picker, `PickGuideTarget`). The engaged pick is a fight already on and is not filtered.
        if (!engagedOnly && laterStepKill(creature))
        {
            ++party.PullRefused["later_step_kill"];
            continue;
        }

        // An encounter boss heads no walk-clear pull: the guide's kill step (or the proximity pick) opens on it once
        // its room is clear (`PickBossRoomTrash`), whichever boss of the encounter the step names.
        if (onTheWay && IsEncounterBoss(creature))
        {
            ++party.PullRefused["walk_clear_boss"];
            continue;
        }

        // The density gate: the one pass-over decision both
        // pull paths ask. It replaces the room skip above, because the room skip
        // was a property of the room that never became false - the party could
        // stand in front of a boss for ever and never open on it. What the gate
        // reads is live: how many creatures are already fighting the party, how
        // many un-engaged hostiles the pull would drag in, and how hurt the
        // puller is.
        if (std::string const why = density.Refusal(bot, creature); !why.empty())
        {
            LogPullRefusal(bot, creature, why);
            if (densityRefused && std::string_view(PullRefusalKey(why)) != "max_nearby")
                ++*densityRefused;
            continue;
        }

        // A creature beside an encounter boss that is not fighting is never walked to: on the walk it is pulled by a
        // ranged taunt (or passed over), and in a fight already on the party waits for it where it stands.
        bool const nearBoss = nearUnengagedBoss(creature);
        if (nearBoss && (engagedOnly || !onTheWay || !RangedPullable(controller, bot, run, creature)))
        {
            ++party.PullRefused["near_boss"];
            continue;
        }
        if (nearBoss)
        {
            ++party.PullRefused["ranged_near_boss"];
            party.RangedPullTarget = creature->GetGUID();
            outPack = { creature->GetGUID() };
            return creature;
        }

        refusalScope.Stop();

        if (probes && probed >= probes)
            break;

        ++probed;

        Movement::PointsArray points;
        PullReach const reach = reaches(creature, points);

        if (reach != PullReach::Yes)
        {
            // A pack the on-mesh pathfinder cannot reach *from
            // a link mouth* is exactly what an authored traversal link is for.
            // The hop consumes the pick, and the march re-asks from the far mouth.
            if (BotCrossOrders::TryCross(bot, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), "nopath"))
                return nullptr;

            ++party.PullRefused[PullReachKey(reach)];
            // On the walk, a creature the puller cannot walk to (one over a liquid) is pulled to it by its taunt.
            if (onTheWay && !engagedOnly && RangedPullable(controller, bot, run, creature))
            {
                party.RangedPullTarget = creature->GetGUID();
                outPack = { creature->GetGUID() };
                return creature;
            }
            continue;
        }

        // The head's pack (line-of-sight tests over the pool round it) is built only for a candidate that passed the
        // refusal tests and the reach test above: none of them reads it.
        std::vector<ObjectGuid> pack = packOf(creature);

        // A group the path passes is pulled first - it is the one the
        // party meets first. Its own path is asked the same question, a bounded
        // number of times; a group on the way that the gate refuses, or that the
        // puller cannot reach, gives the whole candidate up for this tick (the
        // way to it goes through a fight the run may not open).
        std::set<ObjectGuid> visited{ creature->GetGUID() };
        bool blocked = false;
        for (uint32 hop = 0; hop < BOT_DUNGEON_PATH_HOPS; ++hop)
        {
            Creature* const first = firstOnPath(creature, pack, points, visited);
            if (!first)
                break;

            // The route keeps its order: a pack of a later route pull is walked round where a way leads round it.
            if (onlySpawns && !hop && run.PullRoute.Route)
            {
                BotDungeonRoute::Pull const* const own = run.PullRoute.Route->PullOfSpawn(creature->GetSpawnId());
                BotDungeonRoute::Pull const* const other = run.PullRoute.Route->PullOfSpawn(first->GetSpawnId());
                if (own && other && other->Place() > own->Place() && BotPullApproachOrders::WayRound(bot, run, creature, pack))
                    break;
            }

            if (hop + 1 == BOT_DUNGEON_PATH_HOPS)
            {
                blocked = true;
                break;
            }

            visited.insert(first->GetGUID());

            // The path's first group is the head instead: a later guide step's kill target is no head either.
            if (!engagedOnly && laterStepKill(first))
            {
                ++party.PullRefused["later_step_kill"];
                blocked = true;
                break;
            }

            if (std::string const why = density.Refusal(bot, first); !why.empty())
            {
                LogPullRefusal(bot, first, why);
                if (densityRefused && std::string_view(PullRefusalKey(why)) != "max_nearby")
                    ++*densityRefused;
                blocked = true;
                break;
            }

            Movement::PointsArray firstPoints;
            if (PullReach const firstReach = reaches(first, firstPoints); firstReach != PullReach::Yes)
            {
                ++party.PullRefused[Trinity::StringFormat("on_path_{}", PullReachKey(firstReach))];
                blocked = true;
                break;
            }

            creature = first;
            pack = packOf(first);
            points = std::move(firstPoints);
            ++party.PullRefused["on_path"];
        }

        if (blocked)
        {
            ++party.PullRefused["on_path_blocked"];
            continue;
        }

        // The pull row's `linked`: the whole one-hop group over the head's pool; `linked_puller_pool`: what the same
        // rule gives over the candidates limited to the puller's range (and sight, on the walk).
        party.PackLinked = uint32(LinkedPack(bot, creature, headPool(creature), packRadius, 0).size());
        std::vector<Unit*> pullerPool = candidates;
        skipFiltered(pullerPool, creature);
        party.PackLinkedPuller = uint32(LinkedPack(bot, creature, pullerPool, packRadius, 0).size());

        outPack = std::move(pack);
        return creature;
    }

    // Nothing in sight on the way: a creature below the puller's floor out of its sight is pulled by the ranged pull
    // from a sight point (`PickRangedPullPoint`); one with no such point is given up once, named.
    if (onTheWay && !engagedOnly && !belowSight.empty())
    {
        std::sort(belowSight.begin(), belowSight.end(), [bot](Unit const* a, Unit const* b)
            { return bot->GetExactDist2d(a) < bot->GetExactDist2d(b); });
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(bot, BotRotationDsl::DerivedSpell::Taunt);
        SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, bot->GetMap()->GetDifficultyID()) : nullptr;
        for (Unit* unit : belowSight)
        {
            Creature* const creature = unit->ToCreature();
            if (!info || !creature || !creature->IsAlive() || party.PullSkip.count(creature->GetGUID())
                || party.RangedPullDone.count(creature->GetGUID()) || IsEncounterBoss(creature) || laterStepKill(creature)
                || BotAI::HoldsUnreachable(bot, creature->GetGUID()) || RouteWalksPast(bot, run, creature)
                || !BotPullerRules::TauntReachesBelow(bot->GetPositionZ() - creature->GetPositionZ(), info->GetMaxRange(false, bot))
                || !density.Refusal(bot, creature).empty() || !RangedPullable(controller, bot, run, creature, /*fromPoint=*/true))
                continue;
            float x = party.RangedPullX, y = party.RangedPullY, z = party.RangedPullZ;
            uint32 tested = 0;
            if (party.RangedPullPointTarget != creature->GetGUID()
                && !PickRangedPullPoint(bot, run, creature, info->GetMaxRange(false, bot), x, y, z, tested))
            {
                party.RangedPullDone.insert(creature->GetGUID());
                TC_LOG_INFO("bots", "Bot '{}' ranged pull given up (no_sight_point, {} points tested): {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd",
                    bot->GetName(), tested, creature->GetEntry(), creature->GetName(), creature->GetSpawnId(), creature->GetPositionX(),
                    creature->GetPositionY(), creature->GetPositionZ(), bot->GetExactDist(creature));
                RunRow("pull", "ranged_pull", bot, run.Group, run.InstanceId).Str("result", "no_sight_point")
                    .UInt("entry", creature->GetEntry()).Str("name", creature->GetName()).UInt("spawn_id", creature->GetSpawnId())
                    .UInt("tested", tested).Real("target_yd", bot->GetExactDist(creature)).Emit();
                continue;
            }
            ++party.PullRefused["ranged_sight_point"];
            party.RangedPullTarget = creature->GetGUID();
            party.RangedPullPointTarget = creature->GetGUID();
            party.RangedPullX = x;
            party.RangedPullY = y;
            party.RangedPullZ = z;
            outPack = { creature->GetGUID() };
            return creature;
        }
    }

    return nullptr;
}

bool BotPullerOrders::PatrolReachable(BotInstanceController& controller, Player* bot, Run& run, Creature* creature)
{
    Party& party = PartyOf(controller, run);
    uint32 const pathId = PatrolPathOf(creature);
    if (!pathId)
        return true;
    WaypointPath const* const path = sWaypointMgr->GetPath(pathId);
    if (!path || path->Nodes.empty())
        return true;

    uint32 const now = getMSTime();
    Party::PatrolReachEntry& entry = party.PatrolReachCache[pathId];
    if (entry.Ms && getMSTimeDiff(entry.Ms, now) < BOT_DUNGEON_PATROL_REACH_MS
        && bot->GetExactDist(entry.X, entry.Y, entry.Z) <= BOT_DUNGEON_PATROL_REACH_MOVED_YARDS)
        return entry.Reached;

    // Every node once (a path walked out and back lists its nodes twice); the first node the puller cannot reach
    // settles it.
    float const reachYards = bot->GetMeleeRange(creature) + BOT_DUNGEON_PULL_REACH_YARDS;
    std::set<std::tuple<int32, int32, int32>> asked;
    bool reached = true;
    uint32 nodes = 0;
    uint32 failedNode = 0;
    PullReach failed = PullReach::Yes;
    for (WaypointNode const& node : path->Nodes)
    {
        if (!asked.emplace(int32(std::lround(node.X)), int32(std::lround(node.Y)), int32(std::lround(node.Z))).second)
            continue;
        ++nodes;
        PullReach const reach = PullPointReach(bot, node.X, node.Y, node.Z, reachYards, nullptr);
        if (reach != PullReach::Yes)
        {
            reached = false;
            failedNode = node.Id;
            failed = reach;
            break;
        }
    }

    entry.Ms = now ? now : 1;
    entry.X = bot->GetPositionX();
    entry.Y = bot->GetPositionY();
    entry.Z = bot->GetPositionZ();
    entry.Reached = reached;

    RunRow("pull", "patrol", bot, run.Group, run.InstanceId).UInt("path", pathId).UInt("entry", creature->GetEntry())
        .Str("name", creature->GetName()).UInt("spawn_id", creature->GetSpawnId()).Bool("reached", reached)
        .UInt("nodes_asked", nodes).UInt("failed_node", failedNode).Str("failed_reach", reached ? "" : PullReachKey(failed))
        .Emit();
    return reached;
}

bool BotPullerOrders::PatrolGate(BotInstanceController& controller, Player* bot, Run& run, PullDensity const& density, Creature*& target,
    std::vector<ObjectGuid>& pack, char const* picker, uint32 now)
{
    Party& party = PartyOf(controller, run);
    if (!target)
        return true;

    // While it waits, the gate is asked again every `BOT_DUNGEON_PATROL_WAIT_EVAL_MS`; the ticks between hold.
    if (!party.PatrolWaitRoamer.IsEmpty() && party.PatrolWaitEvalMs && getMSTimeDiff(party.PatrolWaitEvalMs, now) < BOT_DUNGEON_PATROL_WAIT_EVAL_MS)
        return false;
    party.PatrolWaitEvalMs = now ? now : 1;

    // The wanderers an earlier evaluation of this pull planned in stay in (the pack is picked afresh every tick).
    for (ObjectGuid const& guid : party.PatrolInPack)
        if (std::find(pack.begin(), pack.end(), guid) == pack.end())
            pack.push_back(guid);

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
    Cell::VisitAllObjects(bot->GetPositionX(), bot->GetPositionY(), bot->GetMap(), searcher, BOT_DUNGEON_ROAM_SEARCH_YARDS);

    // On a keystone clock a patrol the route leaves out is not pulled for its own
    // sake, and the wait for it ends when it turns away.
    bool const keystone = run.PullRoute.KeyLevel && run.PullRoute.Route;

    // The planned fight: the tank's spot (the members stand round it) and the head the pull is about to open on.
    std::vector<RoamSpot> const spots{
        { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), BOT_DUNGEON_PARTY_SPREAD_YD },
        { target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), 0.0f } };

    struct Candidate
    {
        Creature* Roamer;
        RoamThreat Threat;
        float Margin;
        char const* Spot;
    };
    std::vector<Candidate> threats;
    bool waitedStillThreat = false;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        if (creature == target || std::find(pack.begin(), pack.end(), creature->GetGUID()) != pack.end()
            || std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end()
            || party.PatrolWaitDone.count(creature->GetGUID()) || BotAI::HoldsUnreachable(bot, creature->GetGUID()))
            continue;

        RoamThreat atTank;
        RoamThreat atHead;
        bool const tank = RoamThreatOf(bot, creature, spots[0].X, spots[0].Y, spots[0].Z, spots[0].ExtraYd, atTank) && atTank.Reaches;
        bool const head = RoamThreatOf(bot, creature, spots[1].X, spots[1].Y, spots[1].Z, 0.0f, atHead) && atHead.Reaches;
        if (!tank && !head)
            continue;
        if (creature->GetGUID() == party.PatrolWaitRoamer)
            waitedStillThreat = true;
        float const tankMargin = tank ? atTank.Distance - atTank.Reach : std::numeric_limits<float>::max();
        float const headMargin = head ? atHead.Distance - atHead.Reach : std::numeric_limits<float>::max();
        if (tankMargin <= headMargin)
            threats.push_back({ creature, atTank, tankMargin, "tank" });
        else
            threats.push_back({ creature, atHead, headMargin, "head" });
    }

    // The creatures that walk one path beside each other are one patrol: \a roamer and the threats with it.
    auto const walkersWith = [&](Creature* roamer)
    {
        std::vector<Creature*> walkers{ roamer };
        uint32 const path = PatrolPathOf(roamer);
        for (Candidate const& other : threats)
            if (path && other.Roamer != roamer && other.Threat.PathId == path && other.Roamer->GetExactDist2d(roamer) <= BOT_DUNGEON_PATROL_BESIDE_YD)
                walkers.push_back(other.Roamer);
        return walkers;
    };

    // The patrol waited on is gone (killed, engaged, its path no longer reaches): the wait ends.
    auto const endWait = [&](char const* result, Creature* roamer, PatrolCourse const* course, uint32 needMs)
    {
        BotEvent row = RunRow("pull", "patrol_wait", bot, run.Group, run.InstanceId);
        row.Str("result", result).UInt("pull_n", run.Pulls + 1)
            .UInt("head_entry", target->GetEntry()).Str("head_name", target->GetName()).UInt("head_spawn", uint32(target->GetSpawnId()))
            .UInt("wait_ms", party.PatrolWaitSinceMs ? getMSTimeDiff(party.PatrolWaitSinceMs, now) : 0).Str("picker", picker);
        if (roamer)
            row.UInt("entry", roamer->GetEntry()).Str("name", roamer->GetName()).UInt("spawn_id", uint32(roamer->GetSpawnId()))
                .UInt("path", PatrolPathOf(roamer)).Real("roamer_yd", bot->GetExactDist2d(roamer));
        if (course)
            row.UInt("node", course->Node).Real("now_margin_yd", course->NowMargin).Bool("away", course->Away)
                .UInt("return_ms", course->ReturnMs == std::numeric_limits<uint32>::max() ? 0 : course->ReturnMs)
                .Bool("never_returns", course->ReturnMs == std::numeric_limits<uint32>::max()).UInt("need_ms", needMs);
        row.Emit();
        // A patrol that only stopped reaching the fight (the tank or the head moved) is asked again next time.
        if (roamer && std::string_view(result) != "gone" && std::string_view(result) != "switched")
            for (Creature* const walker : walkersWith(roamer))
                party.PatrolWaitDone.insert(walker->GetGUID());
        party.PatrolWaitRoamer = ObjectGuid::Empty;
        party.PatrolWaitSinceMs = 0;
    };
    if (!party.PatrolWaitRoamer.IsEmpty() && !waitedStillThreat)
    {
        Creature* const gone = ObjectAccessor::GetCreature(*bot, party.PatrolWaitRoamer);
        endWait("gone", gone && gone->IsAlive() ? gone : nullptr, nullptr, 0);
    }

    if (threats.empty())
        return true;

    // The patrol waited on stays first (so two threats cannot hand the wait back and forth), then the nearest threat.
    ObjectGuid const waited = party.PatrolWaitRoamer;
    std::sort(threats.begin(), threats.end(), [waited](Candidate const& l, Candidate const& r)
    {
        bool const lw = l.Roamer->GetGUID() == waited;
        bool const rw = r.Roamer->GetGUID() == waited;
        if (lw != rw)
            return lw;
        return l.Margin < r.Margin;
    });

    // Every wait of one pull together is bounded at twice the one-patrol cap.
    bool const waitSpent = party.PatrolWaitTotalSinceMs
        && getMSTimeDiff(party.PatrolWaitTotalSinceMs, now) >= 2 * BOT_DUNGEON_PATROL_WAIT_MAX_MS;

    float const packRadius = std::max(0.0f, sBotConfig->Dungeon.PackRadius);
    uint32 const maxPack = uint32(std::max(0, sBotConfig->Dungeon.MaxPackSize));
    float const linkPoolRadius = std::max(packRadius, BOT_DUNGEON_LINK_POOL_YARDS);
    float const assistRadius = sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS);

    auto const laterStepKill = [&](Creature const* creature) -> bool
    {
        return run.Guided && run.Guide
            && std::any_of(run.Guide->Steps.begin(), run.Guide->Steps.end(), [&](BotGuideStep const& step)
                {
                    return step.Action == BotGuideAction::Kill && step.Order > run.Walk.GuideOrder
                        && (step.NpcId ? step.NpcId == creature->GetEntry() : (!step.NpcName.empty() && step.NpcName == creature->GetName()));
                });
    };

    // Case b: whether the roamer can be pulled alone from here. Empty = yes (\a outPack is its pack).
    auto const aloneRefusal = [&](Creature* roamer, std::vector<ObjectGuid>& outPack) -> std::string
    {
        if (laterStepKill(roamer))
            return "later_step_kill";
        if (keystone && !run.PullRoute.Route->Holds(roamer->GetSpawnId()))
            return "off_route";
        if (!density.Refusal(bot, roamer).empty())
            return "density";

        struct Around
        {
            Player* Bot;
            bool operator()(Unit* unit) const
            {
                Creature* const creature = unit ? unit->ToCreature() : nullptr;
                return IsFightableHostile(Bot, creature);
            }
        } const around{ bot };
        std::vector<Unit*> pool;
        Trinity::UnitListSearcher poolSearcher(bot->GetPhaseShift(), pool, around);
        Cell::VisitAllObjects(roamer->GetPositionX(), roamer->GetPositionY(), bot->GetMap(), poolSearcher, linkPoolRadius);
        pool.erase(std::remove_if(pool.begin(), pool.end(),
            [bot](Unit const* unit) { return BotAI::HoldsUnreachable(bot, unit->GetGUID()); }), pool.end());
        outPack = LinkedPack(bot, roamer, pool, packRadius, maxPack);

        CreatureGroup const* const formation = roamer->GetFormation();
        for (ObjectGuid const& guid : outPack)
            if (Creature* const member = ObjectAccessor::GetCreature(*bot, guid))
            {
                if (member != roamer && (!formation || member->GetFormation() != formation))
                    return "pack_linked";
                if (laterStepKill(member))
                    return "pack_later_step_kill";
            }

        // No other un-engaged creature's aggro or assist radius covers the roamer where it stands.
        for (Unit* unit : pool)
        {
            Creature* const other = unit ? unit->ToCreature() : nullptr;
            if (!other || other->IsInCombat() || !other->HasReactState(REACT_AGGRESSIVE)
                || std::find(outPack.begin(), outPack.end(), other->GetGUID()) != outPack.end())
                continue;
            float const d = other->GetExactDist2d(roamer);
            if (d <= other->GetAttackDistance(bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN || d <= assistRadius)
                return "covered";
        }

        // Nor the tank's spot, where the fight is held.
        Creature* nearest = nullptr;
        float margin = 0.0f;
        if (!BotWakeGate::ClearOfUnengaged(bot, run, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), nearest, margin, 0.0f,
                /*roamFar=*/true, BOT_DUNGEON_PARTY_SPREAD_YD, &outPack))
            return "spot_not_clear";

        Movement::PointsArray points;
        PullReach reach = PullPointReach(bot, roamer->GetPositionX(), roamer->GetPositionY(), roamer->GetPositionZ(),
            bot->GetMeleeRange(roamer) + BOT_DUNGEON_PULL_REACH_YARDS, &points);
        if (reach == PullReach::Yes && !PatrolReachable(controller, bot, run, roamer))
            reach = PullReach::Patrol;
        if (reach != PullReach::Yes)
            return PullReachKey(reach);

        // Nor the tank's walk out to it.
        for (size_t i = 1; i < points.size(); ++i)
        {
            G3D::Vector3 const& a = points[i - 1];
            G3D::Vector3 const& b = points[i];
            float const len = std::hypot(b.x - a.x, b.y - a.y);
            uint32 const steps = std::max<uint32>(1, uint32(len / BOT_DUNGEON_PATROL_WALK_STEP_YD));
            for (uint32 k = 1; k <= steps; ++k)
            {
                float const t = float(k) / float(steps);
                float const x = a.x + t * (b.x - a.x);
                float const y = a.y + t * (b.y - a.y);
                float const z = a.z + t * (b.z - a.z);
                if (roamer->GetExactDist2d(x, y) <= bot->GetMeleeRange(roamer) + BOT_DUNGEON_PULL_REACH_YARDS)
                    return std::string();
                if (!BotWakeGate::ClearOfUnengaged(bot, run, x, y, z, nearest, margin, 0.0f, false, 0.0f, &outPack))
                    return "walk_not_clear";
            }
        }
        return std::string();
    };

    uint32 const needMs = BOT_DUNGEON_PATROL_WAIT_RETURN_MS + BOT_DUNGEON_PATROL_WAIT_PER_MEMBER_MS * uint32(std::max<size_t>(1, pack.size()));

    for (Candidate const& candidate : threats)
    {
        Creature* const roamer = candidate.Roamer;

        std::vector<ObjectGuid> roamPack;
        std::string const refused = aloneRefusal(roamer, roamPack);
        if (refused.empty())
        {
            if (party.PatrolWaitRoamer == roamer->GetGUID())
                endWait("first", roamer, nullptr, 0);
            RunRow("pull", "patrol_first", bot, run.Group, run.InstanceId).UInt("pull_n", run.Pulls + 1)
                .UInt("head_entry", target->GetEntry()).Str("head_name", target->GetName())
                .UInt("head_spawn", uint32(target->GetSpawnId()))
                .UInt("entry", roamer->GetEntry()).Str("name", roamer->GetName()).UInt("spawn_id", uint32(roamer->GetSpawnId()))
                .UInt("path", candidate.Threat.PathId).Real("wander_yd", candidate.Threat.Wander)
                .Real("path_yd", candidate.Threat.Distance).Real("reach_yd", candidate.Threat.Reach)
                .Real("roamer_yd", bot->GetExactDist2d(roamer)).UInt("pack", uint32(roamPack.size()))
                .Str("spot", candidate.Spot).Str("picker", picker).Emit();

            party.PackLinked = party.PackLinkedPuller = uint32(roamPack.size());
            target = roamer;
            pack = std::move(roamPack);
            return true;
        }

        if (party.PatrolFirstRefused.insert(roamer->GetGUID()).second)
            RunRow("pull", "patrol_first_refused", bot, run.Group, run.InstanceId).Str("why", refused)
                .UInt("head_entry", target->GetEntry()).UInt("head_spawn", uint32(target->GetSpawnId()))
                .UInt("entry", roamer->GetEntry()).Str("name", roamer->GetName()).UInt("spawn_id", uint32(roamer->GetSpawnId()))
                .UInt("path", candidate.Threat.PathId).Real("wander_yd", candidate.Threat.Wander)
                .Real("path_yd", candidate.Threat.Distance).Real("reach_yd", candidate.Threat.Reach)
                .Str("spot", candidate.Spot).Str("picker", picker).Emit();

        // A wanderer has no path to walk away along: it stays a part of the fight, so the pull plans it in.
        if (!candidate.Threat.PathId)
        {
            if (!laterStepKill(roamer))
            {
                pack.push_back(roamer->GetGUID());
                party.PatrolInPack.insert(roamer->GetGUID());
                BotEvent row = RunRow("pull", "patrol_wait", bot, run.Group, run.InstanceId);
                row.Str("result", "in_pack").Str("why", refused).UInt("pull_n", run.Pulls + 1)
                    .UInt("head_entry", target->GetEntry()).Str("head_name", target->GetName()).UInt("head_spawn", uint32(target->GetSpawnId()))
                    .UInt("entry", roamer->GetEntry()).Str("name", roamer->GetName()).UInt("spawn_id", uint32(roamer->GetSpawnId()))
                    .Real("wander_yd", candidate.Threat.Wander).Real("path_yd", candidate.Threat.Distance)
                    .Real("reach_yd", candidate.Threat.Reach).Real("roamer_yd", bot->GetExactDist2d(roamer))
                    .UInt("wait_ms", 0).Str("picker", picker).Emit();
            }
            party.PatrolWaitDone.insert(roamer->GetGUID());
            continue;
        }

        // A gather carried into a boss waits as its puller sets out, past the patrol's walk with the pack (`BotPatrolOrders::DrawHolds`): a wait here
        // comes on top of that one, and the patrol is back when it is asked.
        if (keystone && BotCarryOrders::IntoOf(run, target))
        {
            party.PatrolWaitDone.insert(roamer->GetGUID());
            continue;
        }

        // On a keystone clock a patrol the party lives through beside the planned pack is not waited for: it joins the fight if it comes.
        if (keystone && party.PatrolWaitRoamer != roamer->GetGUID())
        {
            std::vector<Creature*> fight = walkersWith(roamer);
            std::size_t const walkers = fight.size();
            for (ObjectGuid const& guid : pack)
                if (Creature* const member = ObjectAccessor::GetCreature(*bot, guid); member && member->IsAlive())
                    fight.push_back(member);
            if (std::ranges::find(fight, target) == fight.end())
                fight.push_back(target);
            double killSec = 0.0;
            if (BotGatherCapacity::FitsBeside(controller, bot, run, {}, fight, killSec))
            {
                for (std::size_t i = 0; i < walkers; ++i)
                    party.PatrolWaitDone.insert(fight[i]->GetGUID());
                RunRow("pull", "patrol_wait", bot, run.Group, run.InstanceId).Str("result", "fits").UInt("pull_n", run.Pulls + 1)
                    .UInt("head_entry", target->GetEntry()).Str("head_name", target->GetName()).UInt("head_spawn", uint32(target->GetSpawnId()))
                    .UInt("entry", roamer->GetEntry()).Str("name", roamer->GetName()).UInt("spawn_id", uint32(roamer->GetSpawnId()))
                    .UInt("walkers", uint32(walkers)).UInt("pack", uint32(pack.size())).Real("kill_sec", float(killSec))
                    .UInt("wait_ms", 0).Str("picker", picker).Emit();
                continue;
            }
        }

        // Case a: wait until it walks away with a long enough walk back.
        PatrolCourse course;
        if (!PatrolCourseOf(roamer, candidate.Threat.PathId, roamer->GetAttackDistance(bot), spots, course))
        {
            party.PatrolWaitDone.insert(roamer->GetGUID());
            continue;
        }

        bool const waitingOnIt = party.PatrolWaitRoamer == roamer->GetGUID();
        if (BotPatrolRules::WaitEnds(course.Away, course.NowMargin > 0.0f, course.ReturnMs, needMs, waitingOnIt, keystone))
        {
            if (!waitingOnIt)
                party.PatrolWaitSinceMs = 0;
            endWait("away", roamer, &course, needMs);
            continue;
        }

        if ((waitingOnIt && getMSTimeDiff(party.PatrolWaitSinceMs, now) >= BOT_DUNGEON_PATROL_WAIT_MAX_MS) || waitSpent)
        {
            if (!waitingOnIt)
                party.PatrolWaitSinceMs = 0;
            // The cap: case b was asked above and refused, so the planned pull goes on.
            endWait("gave_up", roamer, &course, needMs);
            continue;
        }

        if (!waitingOnIt)
        {
            if (!party.PatrolWaitRoamer.IsEmpty())
            {
                Creature* const prior = ObjectAccessor::GetCreature(*bot, party.PatrolWaitRoamer);
                endWait("switched", prior, nullptr, 0);
            }
            party.PatrolWaitRoamer = roamer->GetGUID();
            party.PatrolWaitSinceMs = now ? now : 1;
            if (!party.PatrolWaitTotalSinceMs)
                party.PatrolWaitTotalSinceMs = party.PatrolWaitSinceMs;
            RunRow("pull", "patrol_wait", bot, run.Group, run.InstanceId).Str("result", "begin").Str("why", refused)
                .UInt("pull_n", run.Pulls + 1)
                .UInt("head_entry", target->GetEntry()).Str("head_name", target->GetName()).UInt("head_spawn", uint32(target->GetSpawnId()))
                .UInt("entry", roamer->GetEntry()).Str("name", roamer->GetName()).UInt("spawn_id", uint32(roamer->GetSpawnId()))
                .UInt("path", candidate.Threat.PathId).Real("path_yd", candidate.Threat.Distance).Real("reach_yd", candidate.Threat.Reach)
                .Real("roamer_yd", bot->GetExactDist2d(roamer)).UInt("node", course.Node).Real("now_margin_yd", course.NowMargin)
                .Bool("away", course.Away).UInt("return_ms", course.ReturnMs == std::numeric_limits<uint32>::max() ? 0 : course.ReturnMs)
                .UInt("need_ms", needMs).UInt("pack", uint32(pack.size())).Str("spot", candidate.Spot).Str("picker", picker).Emit();
        }
        return false;
    }

    return true;
}

void BotPullerOrders::DropUnreachableMembers(BotInstanceController& controller, Player* bot, Run& run, Creature* head, std::vector<ObjectGuid>& pack,
    std::set<ObjectGuid> const& engaged)
{
    Party& party = PartyOf(controller, run);
    pack.erase(std::remove_if(pack.begin(), pack.end(), [&](ObjectGuid const& guid)
    {
        if ((head && guid == head->GetGUID()) || engaged.count(guid))
            return false;
        Creature* const member = ObjectAccessor::GetCreature(*bot, guid);
        if (!member || !member->IsAlive())
            return false;
        PullReach reach = PullPointReach(bot, member->GetPositionX(), member->GetPositionY(), member->GetPositionZ(),
            bot->GetMeleeRange(member) + BOT_DUNGEON_PULL_REACH_YARDS, nullptr);
        if (reach == PullReach::Yes && !PatrolReachable(controller, bot, run, member))
            reach = PullReach::Patrol;
        if (reach == PullReach::Yes)
            return false;
        ++party.PullRefused["member_unreachable"];
        ++party.PullRefused[Trinity::StringFormat("member_{}", PullReachKey(reach))];
        return true;
    }), pack.end());
}

bool BotPullerOrders::CollectPackAround(Player* bot, Creature* anchor, std::vector<ObjectGuid>& outPack)
{
    float const packRadius = std::max(0.0f, sBotConfig->Dungeon.PackRadius);
    uint32 const maxPack = uint32(std::max(0, sBotConfig->Dungeon.MaxPackSize));

    // The pool the linked pack is drawn from reaches past the pack
    // radius, so the assistance hop from the pack's edge is still in it.
    float const poolRadius = std::max(packRadius, BOT_DUNGEON_LINK_POOL_YARDS);

    struct AroundCheck
    {
        Player* Bot;
        float X;
        float Y;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || !IsFightableHostile(Bot, creature))
                return false;

            return BotDungeonPackMath::InRadius2D(creature->GetPositionX(), creature->GetPositionY(), X, Y, RadiusSq);
        }
    } check{ bot, anchor->GetPositionX(), anchor->GetPositionY(), poolRadius * poolRadius };

    std::vector<Unit*> nearby;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), nearby, check);
    Cell::VisitAllObjects(anchor->GetPositionX(), anchor->GetPositionY(), bot->GetMap(), searcher, poolRadius);

    outPack = LinkedPack(bot, anchor, nearby, packRadius, maxPack);
    return true;
}

bool BotPullerOrders::NearUnengagedBoss(Player* bot, Creature* creature)
{
    if (!creature || IsEncounterBoss(creature))
        return false;
    std::list<Creature*> near;
    Trinity::AnyUnitInObjectRangeCheck check(creature, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE, false, true);
    Trinity::CreatureListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(creature, near, check);
    Cell::VisitGridObjects(creature, searcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
    for (Creature* boss : near)
    {
        if (!boss->IsAlive() || boss->IsInCombat() || !IsEncounterBoss(boss) || !bot->IsValidAttackTarget(boss))
            continue;
        if (std::fabs(boss->GetPositionZ() - creature->GetPositionZ()) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT)
            continue;
        if (creature->GetExactDist2d(boss) <= AggroRadius(boss, bot) + BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD)
            return true;
    }
    return false;
}

bool BotPullerOrders::NearUnengagedBossAmong(Player* bot, Creature* creature, std::vector<Creature*> const& bosses)
{
    if (!creature || IsEncounterBoss(creature))
        return false;
    for (Creature* boss : bosses)
    {
        if (!boss->InSamePhase(creature->GetPhaseShift()) || !creature->IsWithinDist(boss, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE, false))
            continue;
        if (!bot->IsValidAttackTarget(boss))
            continue;
        if (std::fabs(boss->GetPositionZ() - creature->GetPositionZ()) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT)
            continue;
        if (creature->GetExactDist2d(boss) <= AggroRadius(boss, bot) + BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD)
            return true;
    }
    return false;
}

bool BotPullerOrders::RangedPullable(BotInstanceController& controller, Player* bot, Run& run, Creature const* creature, bool fromPoint)
{
    Party& party = PartyOf(controller, run);
    char const* why = nullptr;
    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(bot, BotRotationDsl::DerivedSpell::Taunt);
    SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, bot->GetMap()->GetDifficultyID()) : nullptr;
    if (!creature || !creature->IsAlive() || creature->IsInCombat())
        why = "in_combat";
    else if (party.RangedPullDone.count(creature->GetGUID()))
        why = "tried";
    else if (!info)
        why = "no_taunt";
    else if (bot->GetSpellHistory()->HasCooldown(info))
        why = "taunt_cooldown";
    else if (!fromPoint && !bot->IsWithinDistInMap(creature, info->GetMaxRange(false, bot)))
        why = "out_of_range";
    else if (!fromPoint && !bot->IsWithinLOSInMap(creature))
        why = "out_of_sight";
    if (!why)
        return true;
    // Each refusal reason once per creature, so a creature the ranged pull never reaches says why.
    if (creature && std::string_view(why) != "in_combat" && std::string_view(why) != "tried"
        && party.RangedPullRefusedLogged.insert({ creature->GetGUID(), why }).second)
        TC_LOG_INFO("bots", "Bot '{}' ranged pull refused ({}): {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd from ({:.1f}, {:.1f}, {:.1f})",
            bot->GetName(), why, creature->GetEntry(), creature->GetName(), creature->GetSpawnId(), creature->GetPositionX(),
            creature->GetPositionY(), creature->GetPositionZ(), bot->GetExactDist(creature), bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ());
    return false;
}

bool BotPullerOrders::RangedPullTaunt(Player* bot, Run& run, Unit* target)
{
    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(bot, BotRotationDsl::DerivedSpell::Taunt);
    if (bot->IsNonMeleeSpellCast(false))
        bot->InterruptNonMeleeSpells(false);
    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "ranged_pull"))
    {
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
    }
    BotAI::FaceForAction(bot, target);
    SpellCastResult const result = taunt ? bot->CastSpell(target, taunt, CastSpellExtraArgs()) : SPELL_FAILED_UNKNOWN;
    TC_LOG_INFO("bots", "Bot '{}' ranged pull: {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd, taunt {}: {}",
        bot->GetName(), target->GetEntry(), target->GetName(), target->ToCreature() ? target->ToCreature()->GetSpawnId() : 0,
        target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), bot->GetExactDist(target), taunt,
        result == SPELL_CAST_OK ? "cast" : "failed");
    RunRow("pull", "ranged_pull", bot, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "taunted" : "failed")
        .UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("taunt", taunt).UInt("cast_result", uint32(result))
        .Real("target_yd", bot->GetExactDist(target)).Emit();
    if (result == SPELL_CAST_OK && bot->GetVictim() != target)
        bot->Attack(target, false);
    return result == SPELL_CAST_OK;
}

void BotPullerOrders::RangedPullGiveUp(Player* bot, Run& run, Unit* target, char const* why)
{
    TC_LOG_INFO("bots", "Bot '{}' ranged pull given up ({}): {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd",
        bot->GetName(), why, target->GetEntry(), target->GetName(), target->ToCreature() ? target->ToCreature()->GetSpawnId() : 0,
        target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), bot->GetExactDist(target));
    RunRow("pull", "ranged_pull", bot, run.Group, run.InstanceId).Str("result", "given_up").Str("why", why)
        .UInt("entry", target->GetEntry()).Str("name", target->GetName()).Real("target_yd", bot->GetExactDist(target)).Emit();
    // The pack's idle clock is spent: the next tick gives the pack up (`never_engaged`) and the walk goes on.
    run.Pull.PackIdleMs = std::numeric_limits<uint32>::max() / 2;
}

void BotPullerOrders::RangedPullWalkStep(BotInstanceController& controller, Player* bot, Run& run)
{
    Party& party = PartyOf(controller, run);
    Creature* const target = run.Pack.empty() ? nullptr : ObjectAccessor::GetCreature(*bot, run.Pack.front());
    if (!target || !target->IsAlive() || target->IsInCombat())
    {
        party.RangedPullWalking = false;
        return;
    }
    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(bot, BotRotationDsl::DerivedSpell::Taunt);
    SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, bot->GetMap()->GetDifficultyID()) : nullptr;
    bool const arrived = bot->GetExactDist(party.RangedPullX, party.RangedPullY, party.RangedPullZ) <= 1.5f;
    bool const sees = info && bot->IsWithinDistInMap(target, info->GetMaxRange(false, bot)) && bot->IsWithinLOSInMap(target);
    // On the point the taunt is cast once (a failure there is left to the pack's idle timeout); on the way, whenever the
    // tank sees the target in range, at most once a second, and the walk goes on after a failure.
    uint32 const now = getMSTime();
    if (arrived || (sees && (!party.RangedPullTryMs || getMSTimeDiff(party.RangedPullTryMs, now) >= 1000)))
    {
        party.RangedPullTryMs = now ? now : 1;
        bool const cast = RangedPullTaunt(bot, run, target);
        if (cast || arrived)
        {
            party.RangedPullWalking = false;
            if (!cast)
                RangedPullGiveUp(bot, run, target, "taunt_failed_on_point");
            return;
        }
    }
    MotionMaster* const motion = bot->GetMotionMaster();
    bool const pointing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && bot->isMoving();
    if (!pointing && BotAI::MayMoveBot(bot, MoveOwner::Run, "ranged_pull_point"))
        motion->MovePoint(0, party.RangedPullX, party.RangedPullY, party.RangedPullZ);
}

bool BotPullerOrders::PickRangedPullPoint(Player* tank, Run const& run, Creature* target, float range, float& outX, float& outY,
    float& outZ, uint32& tested)
{
    tested = 0;
    Map* const map = tank->GetMap();
    PhaseShift const& phase = tank->GetPhaseShift();
    float const eye = tank->GetCollisionHeight();
    float const tz = tank->GetPositionZ();

    struct BossCheck
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && !creature->IsInCombat() && IsEncounterBoss(creature)
                && Bot->IsValidAttackTarget(creature);
        }
    } bossCheck{ tank };
    std::vector<Unit*> bosses;
    Trinity::UnitListSearcher bossSearcher(phase, bosses, bossCheck);
    Cell::VisitAllObjects(tank->GetPositionX(), tank->GetPositionY(), map, bossSearcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
    auto const nearBoss = [&](float x, float y, float z)
    {
        for (Unit* unit : bosses)
            if (std::fabs(unit->GetPositionZ() - z) <= BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT
                && unit->GetExactDist2d(x, y) <= AggroRadius(unit->ToCreature(), tank) + BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD)
                return true;
        return false;
    };
    std::vector<ObjectGuid> const exclude{ target->GetGUID() };
    auto const clear = [&](float x, float y, float z)
    {
        Creature* nearest = nullptr;
        float margin = 0.0f;
        return !nearBoss(x, y, z) && BotWakeGate::ClearOfUnengaged(tank, run, x, y, z, nearest, margin, 0.0f, false, 0.0f, &exclude);
    };

    // The candidates: points of the tank's own floor on rings round the target, inside the taunt's range, nearest to
    // the tank first.
    struct Candidate { float X, Y, Z, Walk; };
    std::vector<Candidate> candidates;
    for (float r = 6.0f; r <= range - 1.0f; r += BOT_DUNGEON_SIGHT_RING_STEP_YD)
        for (uint32 i = 0; i < BOT_DUNGEON_SIGHT_BEARINGS; ++i)
        {
            float const a = float(i) * 2.0f * float(M_PI) / float(BOT_DUNGEON_SIGHT_BEARINGS);
            float const x = target->GetPositionX() + std::cos(a) * r;
            float const y = target->GetPositionY() + std::sin(a) * r;
            float const z = map->GetHeight(phase, x, y, tz + 4.0f, true, 10.0f);
            if (!std::isfinite(z) || z <= INVALID_HEIGHT || std::fabs(z - tz) > 1.5f || map->IsInWater(phase, x, y, z)
                || target->GetExactDist(x, y, z) > range - 1.0f || !clear(x, y, z))
                continue;
            candidates.push_back({ x, y, z, tank->GetExactDist2d(x, y) });
        }
    std::sort(candidates.begin(), candidates.end(), [](Candidate const& a, Candidate const& b) { return a.Walk < b.Walk; });

    uint32 paths = 0;
    for (Candidate const& c : candidates)
    {
        if (tested >= BOT_DUNGEON_SIGHT_MAX_STOPS || paths >= BOT_DUNGEON_SIGHT_MAX_PATHS)
            break;
        ++tested;
        float ux, uy, uz;
        target->GetHitSpherePointFor({ c.X, c.Y, c.Z + eye }, ux, uy, uz);
        if (!BotSteer::EyesMeetAt(map, phase, c.X, c.Y, c.Z + eye, ux, uy, uz))
            continue;
        // The taunt's own test (`Spell::IsWithinLOS` with the target as the source, `WorldObject::IsWithinLOSInMap`): from
        // the target's hit-sphere point to the caster's position raised by the target's collision height.
        if (!map->isInLineOfSight(phase, ux, uy, uz, c.X, c.Y, c.Z + target->GetCollisionHeight(), LINEOFSIGHT_ALL_CHECKS,
                VMAP::ModelIgnoreFlags::M2))
            continue;
        ++paths;
        PathGenerator path(tank);
        if (!path.CalculatePath(c.X, c.Y, c.Z, false)
            || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)))
            continue;
        Movement::PointsArray const& points = path.GetPath();
        if (points.empty())
            continue;
        G3D::Vector3 const end = points.back();
        if (std::hypot(end.x - c.X, end.y - c.Y) > 2.0f || std::fabs(end.z - c.Z) > 3.0f
            || path.GetPathLength() > c.Walk * 1.8f + 10.0f)
            continue;
        bool blocked = false;
        for (size_t i = 1; i < points.size() && !blocked; ++i)
        {
            G3D::Vector3 const from = points[i - 1];
            G3D::Vector3 const to = points[i];
            uint32 const steps = std::max<uint32>(1, uint32(std::ceil((to - from).length() / 2.0f)));
            for (uint32 step = 1; step <= steps && !blocked; ++step)
            {
                G3D::Vector3 const p = from + (to - from) * (float(step) / float(steps));
                blocked = !clear(p.x, p.y, p.z);
            }
        }
        if (blocked)
            continue;
        outX = end.x;
        outY = end.y;
        outZ = end.z;
        return true;
    }
    return false;
}

uint32 BotPullerOrders::KillStepBossState(Player* bot, Run const& run, BotGuideStep const& step)
{
    InstanceScript* script = nullptr;
    uint32 bossIndex = 0;
    if (BotGuideWalkOrders::GuideLinkedEncounter(bot, run, step, script, bossIndex))
        return script->GetBossState(bossIndex);
    if (step.Action != BotGuideAction::Kill || !step.NpcId)
        return TO_BE_DECIDED;
    Map* const map = bot ? bot->GetMap() : nullptr;
    InstanceMap* const instanceMap = map && map->GetId() == run.MapId ? map->ToInstanceMap() : nullptr;
    if (InstanceScript* const instance = instanceMap ? instanceMap->GetInstanceScript() : nullptr)
        if (Optional<uint32> boss = instance->GetBossIdOfCreatureEntry(step.NpcId))
            return instance->GetBossState(*boss);
    return TO_BE_DECIDED;
}

void BotPullerOrders::LogBossPullTrash(BotInstanceController& controller, Player* bot, Run& run, BotGuideStep const& step, float x, float y, float z)
{
    Party& party = PartyOf(controller, run);
    struct TrashCheck
    {
        Player* Bot;
        float X;
        float Y;
        float Z;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || IsEncounterBoss(creature) || !IsFightableHostile(Bot, creature))
                return false;
            float const dx = creature->GetPositionX() - X;
            float const dy = creature->GetPositionY() - Y;
            return dx * dx + dy * dy <= RadiusSq && std::fabs(creature->GetPositionZ() - Z) <= BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT;
        }
    } check{ bot, x, y, z, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE * BOT_DUNGEON_BOSS_PULL_TRASH_RANGE };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(x, y, bot->GetMap(), searcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);

    uint32 inCombat = 0;
    double fightHealth = 0.0, fightFull = 0.0;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        Unit* const victim = creature->GetVictim();
        if (creature->IsInCombat())
        {
            ++inCombat;
            fightHealth += double(creature->GetHealth());
            fightFull += double(creature->GetMaxHealth());
        }
        TC_LOG_INFO("bots", "Bot '{}' boss pull: trash alive at '{}' (order {}): {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd, {:.1f} yd from the tank{}, {}, victim '{}', {}{}",
            bot->GetName(), step.NpcName, step.Order, creature->GetEntry(), creature->GetName(), creature->GetSpawnId(),
            creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), creature->GetExactDist2d(x, y),
            bot->GetExactDist(creature), bot->IsWithinLOSInMap(creature) ? "" : " (out of its sight)",
            creature->IsInCombat() ? "in combat" : "out of combat", victim ? victim->GetName() : std::string(),
            creature->IsFlying() || creature->CanFly() ? "flying" : "ground",
            BotAI::HoldsUnreachable(bot, creature->GetGUID()) || party.PullSkip.count(creature->GetGUID())
                || party.BossRoomUnreachable.count(creature->GetGUID()) ? ", given up" : "");
    }
    TC_LOG_INFO("bots", "Bot '{}' boss pull: '{}' (order {}) in progress with {} trash alive within {:.0f} yd ({} in combat)",
        bot->GetName(), step.NpcName, step.Order, uint32(found.size()), BOT_DUNGEON_BOSS_PULL_TRASH_RANGE, inCombat);
    RunRow("pull", "boss_pull_trash", bot, run.Group, run.InstanceId).UInt("order", step.Order).Str("boss_name", step.NpcName)
        .UInt("alive", uint32(found.size())).UInt("in_combat", inCombat).Real("fight_health", fightHealth)
        .Real("fight_health_pct", fightFull > 0.0 ? 100.0 * fightHealth / fightFull : 0.0).Emit();
}

Creature* BotPullerOrders::PickBossRoomTrash(BotInstanceController& controller, Player* bot, Run& run, Creature* boss, std::vector<ObjectGuid> const& bossPack,
    PullDensity const& density, std::vector<ObjectGuid>& outPack, bool& refused)
{
    Party& party = PartyOf(controller, run);
    refused = false;
    float const range = std::max(0.0f, sBotConfig->Dungeon.BossRoomClearRange);
    if (range <= 0.0f)
        return nullptr;

    // The room is measured round every living boss of the boss's encounter (the twins of a council fight each have one).
    std::vector<Creature*> centres{ boss };
    for (BotEncounter::Policy const& policy : BotEncounter::Policies())
    {
        if (policy.MapId != boss->GetMapId()
            || std::find(policy.BossEntries.begin(), policy.BossEntries.end(), boss->GetEntry()) == policy.BossEntries.end())
            continue;
        for (uint32 entry : policy.BossEntries)
        {
            if (entry == boss->GetEntry())
                continue;
            std::list<Creature*> others;
            boss->GetCreatureListWithEntryInGrid(others, entry, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
            for (Creature* other : others)
                if (other->IsAlive() && std::find(centres.begin(), centres.end(), other) == centres.end())
                    centres.push_back(other);
        }
        break;
    }

    struct RoomCheck
    {
        Player* Bot;
        Creature* Centre;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || creature == Centre || IsEncounterBoss(creature) || !IsFightableHostile(Bot, creature))
                return false;
            if (creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE))
                return false;
            return BotDungeonPackMath::InRadius2D(creature->GetPositionX(), creature->GetPositionY(), Centre->GetPositionX(),
                Centre->GetPositionY(), RadiusSq) && std::fabs(creature->GetPositionZ() - Centre->GetPositionZ()) <= BOT_DUNGEON_PATH_AGGRO_HEIGHT;
        }
    };

    std::vector<Unit*> found;
    std::map<ObjectGuid, Creature*> seenBy;   // a room creature and the boss whose room it stands in
    for (Creature* centre : centres)
    {
        float const reach = range;
        RoomCheck check{ bot, centre, reach * reach };
        std::vector<Unit*> near;
        Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), near, check);
        Cell::VisitAllObjects(centre->GetPositionX(), centre->GetPositionY(), bot->GetMap(), searcher, reach);
        for (Unit* unit : near)
            if (seenBy.emplace(unit->GetGUID(), centre).second)
                found.push_back(unit);
    }

    found.erase(std::remove_if(found.begin(), found.end(), [&](Unit* unit)
    {
        Creature* const creature = unit->ToCreature();
        if (std::find(bossPack.begin(), bossPack.end(), creature->GetGUID()) != bossPack.end())
            return true;
        if (BotAI::HoldsUnreachable(bot, creature->GetGUID()) || party.PullSkip.count(creature->GetGUID()))
            return true;
        if (RouteWalksPast(bot, run, creature))
            return true;
        if (!seenBy[creature->GetGUID()]->IsWithinLOSInMap(creature))
            return true;
        // A creature a guide kill order names is the guide's own target, pulled in its order.
        return run.Guide && std::any_of(run.Guide->Steps.begin(), run.Guide->Steps.end(), [creature](BotGuideStep const& row)
            {
                return row.Action == BotGuideAction::Kill
                    && (row.NpcId ? row.NpcId == creature->GetEntry() : (!row.NpcName.empty() && row.NpcName == creature->GetName()));
            });
    }), found.end());

    if (found.empty())
        return nullptr;

    std::sort(found.begin(), found.end(), [bot](Unit const* left, Unit const* right)
    {
        return bot->GetDistance(left) < bot->GetDistance(right);
    });

    uint32 const probes = std::max<uint32>(1, uint32(std::max(0, sBotConfig->Dungeon.PackProbes)));
    uint32 probed = 0;
    for (Unit* unit : found)
    {
        Creature* const head = unit->ToCreature();
        std::vector<ObjectGuid> pack;
        if (!CollectPackAround(bot, head, pack))
            continue;

        if (std::string const why = density.Refusal(bot, head); !why.empty())
        {
            LogPullRefusal(bot, head, why);
            refused = true;
            return nullptr;
        }

        if (probed >= probes)
            break;
        ++probed;

        // A room creature the puller cannot walk to (one flying over a liquid), or whose melee spot would reach a boss
        // that is not fighting, is pulled to the puller by its taunt; once that was tried, or when the taunt does not
        // reach it, it does not hold the boss: it is named once, and the boss is pulled with it alive.
        bool const nearBoss = NearUnengagedBoss(bot, head);
        PullReach const reach = nearBoss ? PullReach::Yes
            : HeadReach(bot, head, nullptr, [&controller, &run, bot](Creature* c) { return PatrolReachable(controller, bot, run, c); });
        if ((nearBoss || reach != PullReach::Yes) && RangedPullable(controller, bot, run, head))
        {
            party.RangedPullTarget = head->GetGUID();
            RunRow("pull", "boss_room", bot, run.Group, run.InstanceId).Str("result", "ranged_pull").UInt("boss", boss->GetEntry())
                .Str("boss_name", boss->GetName()).UInt("entry", head->GetEntry()).Str("name", head->GetName())
                .UInt("spawn_id", head->GetSpawnId()).Real("boss_yd", head->GetExactDist2d(boss)).Bool("near_boss", nearBoss)
                .Str("reach", PullReachKey(reach)).Emit();
            outPack = { head->GetGUID() };
            return head;
        }
        if (nearBoss || reach != PullReach::Yes)
        {
            ++party.PullRefused[Trinity::StringFormat("boss_room_{}", nearBoss ? "near_boss" : PullReachKey(reach))];
            if (party.BossRoomUnreachable.insert(head->GetGUID()).second)
                TC_LOG_INFO("bots", "Bot '{}' boss room of '{}': {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) is not reached ({}), the boss is not held for it",
                    bot->GetName(), boss->GetName(), head->GetEntry(), head->GetName(), head->GetSpawnId(), head->GetPositionX(),
                    head->GetPositionY(), head->GetPositionZ(), nearBoss ? "near_boss" : PullReachKey(reach));
            continue;
        }

        RunRow("pull", "boss_room", bot, run.Group, run.InstanceId).Str("result", "clear_first").UInt("boss", boss->GetEntry())
            .Str("boss_name", boss->GetName()).UInt("entry", head->GetEntry()).Str("name", head->GetName())
            .UInt("spawn_id", head->GetSpawnId()).Real("boss_yd", head->GetExactDist2d(boss)).UInt("pack", uint32(pack.size()))
            .UInt("left", uint32(found.size())).Emit();
        outPack = std::move(pack);
        return head;
    }

    return nullptr;
}

Creature* BotPullerOrders::PickBossRoomTrashAhead(BotInstanceController& controller, Player* bot, Run& run, BotGuideStep const& step, PullDensity const& density,
    std::vector<ObjectGuid>& outPack, bool& refused)
{
    refused = false;
    if (!step.NpcId || step.Action != BotGuideAction::Kill)
        return nullptr;

    float const roomRange = std::max(0.0f, sBotConfig->Dungeon.BossRoomClearRange);
    float const walkClearRange = std::max(0.0f, sBotConfig->Dungeon.WalkClearRange);
    if (roomRange <= 0.0f)
        return nullptr;

    // The boss is asked about once the puller is within its room's range plus the walk clear's reach of it: the
    // room's trash then stands about as far from the puller as a walk-clear pick does.
    std::list<Creature*> bosses;
    bot->GetCreatureListWithEntryInGrid(bosses, step.NpcId, roomRange + walkClearRange);
    Creature* boss = nullptr;
    for (Creature* candidate : bosses)
    {
        if (!candidate->IsAlive() || candidate->IsInCombat() || !IsEncounterBoss(candidate) || !IsFightableHostile(bot, candidate))
            continue;
        if (!boss || bot->GetDistance(candidate) < bot->GetDistance(boss))
            boss = candidate;
    }
    if (!boss)
        return nullptr;

    std::vector<ObjectGuid> bossPack;
    CollectPackAround(bot, boss, bossPack);
    return PickBossRoomTrash(controller, bot, run, boss, bossPack, density, outPack, refused);
}

bool BotPullerOrders::PickOverlapBoss(BotInstanceController& controller, Player* bot, Run& run, PullPick& pick)
{
    auto const held = [&run](std::string why)
    {
        run.Pull.OverlapHeld = std::move(why);
        return false;
    };
    Creature* const boss = ObjectAccessor::GetCreature(*bot, run.Pull.OverlapBoss);
    if (!boss || !boss->IsAlive() || !WaitsHostile(bot, boss, BotWayRules::WAKES_SOON_MS))
        return held("boss_gone");
    if (!boss->IsInCombat())
    {
        if (BotCarryOrders::HoldsBoss(run, boss))
            return held("boss_carry");
        if (std::string const why = pick.Density.Refusal(bot, boss); !why.empty())
            return held("density:" + why);
        if (HeadReach(bot, boss, nullptr, [&controller, &run, bot](Creature* c) { return PatrolReachable(controller, bot, run, c); }) != PullReach::Yes)
            return held("boss_reach");
    }
    if (!CollectPackAround(bot, boss, pick.Pack))
        return held("boss_pack");
    pick.Target = boss;
    pick.Picker = BotPullerRules::Picker::Guide;
    run.Pull.OverlapHeld = "picked";
    return true;
}

Creature* BotPullerOrders::PickGuideTarget(BotInstanceController& controller, Player* bot, Run& run, BotGuideStep const& step, PullDensity const& density,
    std::vector<ObjectGuid>& outPack, bool* bossRoom, bool* bossRoomHold)
{
    Party& party = PartyOf(controller, run);
    if (bossRoom)
        *bossRoom = false;
    if (bossRoomHold)
        *bossRoomHold = false;

    if (!step.NpcId)
        return nullptr;

    float const range = std::max(0.0f, sBotConfig->Dungeon.PullRange);
    float const anchorX = step.HasWorldCoordinate ? step.WorldX : bot->GetPositionX();
    float const anchorY = step.HasWorldCoordinate ? step.WorldY : bot->GetPositionY();

    struct TargetCheck
    {
        Player* Bot;
        uint32 Entry;
        float X;
        float Y;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || creature->GetEntry() != Entry)
                return false;
            if (!IsFightableHostile(Bot, creature))
                return false;

            return BotDungeonPackMath::InRadius2D(creature->GetPositionX(), creature->GetPositionY(), X, Y, RadiusSq);
        }
    } check{ bot, step.NpcId, anchorX, anchorY, range * range };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(anchorX, anchorY, bot->GetMap(), searcher, range);

    if (found.empty())
        return nullptr;

    // Nearest to the puller first, so a party that has already killed one spawn of it takes the next one it can
    // reach. Each head is asked the reach test `PickNextPack` asks (`HeadReach`), a bounded number of
    // times (`Bot.Dungeon.PackProbes`); a head the puller cannot walk to is counted as `guide_<key>` and the next
    // spawn is tried, so a guide head behind a door or on a floor the mesh does not join is not opened on.
    std::sort(found.begin(), found.end(), [bot](Unit const* left, Unit const* right)
    {
        return bot->GetDistance(left) < bot->GetDistance(right);
    });

    uint32 const probes = uint32(std::max(0, sBotConfig->Dungeon.PackProbes));
    uint32 probed = 0;
    for (Unit* unit : found)
    {
        Creature* const best = unit->ToCreature();
        if (!best)
            continue;

        std::vector<ObjectGuid> pack;
        if (!CollectPackAround(bot, best, pack))
            continue;

        // The one gate both pull paths ask: a guide target the
        // density gate refuses is passed over and named exactly like a proximity
        // candidate, and the caller falls through to the proximity finder - so a
        // guide step still never stops the run dead.
        if (std::string const why = density.Refusal(bot, best); !why.empty())
        {
            LogPullRefusal(bot, best, why);
            return nullptr;
        }

        if (probes && probed >= probes)
            break;
        ++probed;

        PullReach const reach = HeadReach(bot, best, nullptr, [&controller, &run, bot](Creature* c) { return PatrolReachable(controller, bot, run, c); });
        if (reach != PullReach::Yes)
        {
            // Nav-link hops stay with the proximity finder's `nopath` commit, except when the guide head itself is
            // across a link: the hop consumes the tick and the caller returns.
            if (BotCrossOrders::TryCross(bot, best->GetPositionX(), best->GetPositionY(), best->GetPositionZ(), "nopath"))
                return nullptr;

            ++party.PullRefused[Trinity::StringFormat("guide_{}", PullReachKey(reach))];
            continue;
        }

        if (IsEncounterBoss(best))
        {
            std::vector<ObjectGuid> roomPack;
            bool refused = false;
            if (Creature* trash = PickBossRoomTrash(controller, bot, run, best, pack, density, roomPack, refused))
            {
                if (bossRoom)
                    *bossRoom = true;
                outPack = std::move(roomPack);
                return trash;
            }
            // The caller holds the boss while its room's pack is refused, bounded; the boss is returned for after.
            if (refused && bossRoomHold)
                *bossRoomHold = true;
        }

        outPack = std::move(pack);
        return best;
    }

    return nullptr;
}
