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
#include "BotCarryOrders.h"
#include "BotAI.h"
#include "BotCrossOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotDungeonPrepRules.h"
#include "BotDungeonRun.h"
#include "BotEventLog.h"
#include "BotGateOrders.h"
#include "BotGroundWalk.h"
#include "BotGroupEvent.h"
#include "BotGuideMgr.h"
#include "BotGuideWalkOrders.h"
#include "BotHazardMgr.h"
#include "BotIds.h"
#include "BotInstanceController.h"
#include "BotLustOrders.h"
#include "BotKeystoneOrders.h"
#include "BotOrderEmit.h"
#include "BotPaceOrders.h"
#include "BotPassageOrders.h"
#include "BotPrepOrders.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotPullerOrders.h"
#include "BotRecoveryOrders.h"
#include "BotRotationMgr.h"
#include "BotSpawnIndex.h"
#include "BotSteer.h"
#include "BotTravelMgr.h"
#include "ConditionMgr.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SpellAuras.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <shared_mutex>
#include <optional>
#include <vector>

namespace
{
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using Run = BotInstanceController::Run;
    using DungeonBoon = BotDungeonBoon;
    using GateSpawn = BotGateSpawn;

    // The guide boons by map: swapped whole on reload, read from map update threads.
    std::shared_mutex g_boonsLock;
    std::map<uint32, std::vector<BotDungeonBoon>> g_boons;

    // How close the puller stands to the spawn when it has arrived; how close the user stands before it casts the
    // form spell; the settle of the user's click cast (Den of Nalorakk's Burn Incense, 4 s); the tries and the stall after
    // which a spawn is given up; the walk claim and the retry after a refused use.
    constexpr float BOON_ARRIVE_YARDS = 8.0f;
    constexpr float BOON_FORM_YARDS = 6.0f;
    constexpr uint32 BOON_SETTLE_MS = 5000;
    constexpr uint32 BOON_FORM_MS = 1500;   // the form spell's global cooldown before the use
    constexpr uint32 BOON_MAX_TRIES = 5;
    constexpr uint32 BOON_STALL_MS = 90000;
    constexpr uint32 BOON_WALK_MS = 3000;
    constexpr uint32 BOON_RETRY_MS = 1500;
    constexpr uint32 BOON_TRY_MS = 250;
    // The use spell's reach (Burn Incense: Three Yards): the user stands this close to the creature before it clicks.
    constexpr float BOON_USE_YARDS = 2.0f;
    // A chained gather's party stand this close to a boon spawn has the boon used during its gather (Den of Nalorakk's first
    // stand is 28 yards from Warding Incense; the reference Feral burns it 27-31 s into the key while the tank draws the
    // pack, the gather running 16-31 s, and is back in Cat Form for the stand). The members' wait point this close to it
    // serves too: a stand drawn on to an immobile creature lies farther from the spawn than the party's way there.
    constexpr float BOON_STAND_YARDS = 40.0f;
    // A use whose ground a lasting area or an announced impact covers waits, the user fighting on; the ground was last read
    // covered within this.
    constexpr uint32 BOON_GROUND_MS = 750;
    // A user at the spawn stands there for a hit that lands within this, then begins its cast.
    constexpr uint32 BOON_HIT_STAND_MS = 2500;
    // The members' wait point of a chained gather this close to its party stand latches the stand's boon, whatever stands on
    // the user's walk: the members are by the stand and the pack is still on the tank's walk.
    constexpr float BOON_STAND_WAIT_YARDS = 35.0f;
    // An issued order not acknowledged within this is refused{unknown}; a closed record stays this long.
    constexpr uint32 ORDER_ACK_MS = 2000;
    constexpr uint32 KEEP_MS = 60000;

    /// Whether \a member meets the use of \a boon now: a gameobject has no conditions; a creature's spellclick row fits it
    /// (requirements against the live creature, when it is loaded, and the spellclick conditions).
    bool BoonMeets(DungeonBoon const& boon, Player* member, Creature* live)
    {
        if (boon.UseType != 2)
            return true;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(boon.Entry))
        {
            if (live && !info.IsFitToRequirements(member, live))
                continue;
            if (sConditionMgr->IsObjectMeetingSpellClickConditions(boon.Entry, info.spellId, member, live))
                return true;
        }
        return false;
    }

    /// Whether \a order's use waits, its user fighting on: for the ground at its spawn to clear, or for a hit that would break its cast.
    bool GroundWait(Order const& order, uint32 now)
    {
        return (order.Boon.GroundMs && getMSTimeDiff(order.Boon.GroundMs, now) < BOON_GROUND_MS)
            || (order.Boon.HitMs && getMSTimeDiff(order.Boon.HitMs, now) < BOON_GROUND_MS);
    }

    /// The next damage the party's timeline has landing on \a member, ms from now (-1: none).
    int32 NextHitMs(Player* member)
    {
        Group const* const group = member->GetGroup();
        uint64 const mapKey = (uint64(member->GetMap()->GetInstanceId()) << 32) | member->GetMap()->GetId();
        uint32 const now = GameTime::GetGameTimeMS();
        BotTimeline::ListPtr const list = sBotTimeline->Fresh(group ? group->GetGUID() : member->GetGUID(), mapKey, now);
        int32 next = -1;
        if (list)
            for (BotTimeline::Member const& of : list->Members)
                if (of.Guid == member->GetGUID())
                    for (BotTimeline::PathEvent const& event : of.Events)
                        if (int32 const ms = int32(event.Ms) - int32(getMSTimeDiff(list->BuiltMs, now)); event.Kind == 0 && event.Amount > 0.0f && ms >= 0
                            && (next < 0 || ms < next))
                            next = ms;
        return next;
    }

    /// The cast time of \a boon's use.
    uint32 BoonCastMs(DungeonBoon const& boon)
    {
        uint32 castMs = 0;
        if (boon.UseType == 2)
            for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(boon.Entry))
                if (SpellInfo const* const spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE))
                    castMs = std::max(castMs, spell->CalcCastTime());
        return castMs;
    }

    /// Whether \a member can use \a boon: it meets the use now, or it knows the boon's form spell.
    bool BoonCanUse(DungeonBoon const& boon, Player* member, Creature* live)
    {
        return BoonMeets(boon, member, live) || (boon.FormSpell && member->HasSpell(boon.FormSpell));
    }

    /// Whether \a member may leave the puller for \a boon: a member of the run other than the puller (it holds the pack). The party's healer
    /// goes when no other such member can use it.
    bool StandUser(BotInstanceController& controller, Run const& run, DungeonBoon const& boon, Player* member, Creature* live)
    {
        if (!controller.HasMember(member->GetGUID()) || member->GetGUID() == run.Tank)
            return false;
        if (!sBotRotationMgr->IsPartyHealer(member))
            return true;
        Group const* const group = member->GetGroup();
        if (!group)
            return false;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const other = reference.GetSource(); other && other != member && other->GetGUID() != run.Tank && other->IsInWorld()
                && other->GetMap() == member->GetMap() && controller.HasMember(other->GetGUID()) && BoonCanUse(boon, other, live))
                return false;
        return true;
    }

    /// How far a boon spawn may lie from the puller for the party's healer to walk to it: its heals still reach the fight from there.
    constexpr float BOON_HEALER_YARDS = 40.0f;
    constexpr float BOON_HEALTHY_PCT = 70.0f;       // a member at this health lives through a use's cast without a heal
    constexpr float BOON_WALK_ON_YARDS = 15.0f;     // and a healer walks this far in about two seconds

    /// Whether \a member may walk to a spawn at \a x, \a y while the party goes on: the healer only where its heals reach \a puller.
    bool WalkKeepsHealer(Player* member, Player const* puller, float x, float y)
    {
        return !sBotRotationMgr->IsPartyHealer(member) || (puller && puller->GetExactDist2d(x, y) <= BOON_HEALER_YARDS);
    }

    /// Whether the party's healer \a member would leave a member that fights without its heals at a spawn at \a x, \a y. It heals no one during
    /// the use's own cast: a healthy member a few yards out of its reach is back in it as the healer walks on.
    bool LeavesFight(Player* member, float x, float y)
    {
        Group const* const group = member->GetGroup();
        if (!group || !sBotRotationMgr->IsPartyHealer(member))
            return false;
        float const healYd = sBotRotationMgr->HealRange(member);
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const other = reference.GetSource(); other && other != member && other->IsInWorld() && other->IsAlive()
                && other->GetMap() == member->GetMap() && other->IsInCombat()
                && other->GetExactDist2d(x, y) > healYd + (other->GetHealthPct() >= BOON_HEALTHY_PCT ? BOON_WALK_ON_YARDS : 0.0f))
                return true;
        return false;
    }

    BotEvent BoonRow(char const* type, Player const* actor, Run const& run)
    {
        BotEvent ev("Group", "boon", type);
        ev.Bot(actor).By("   ");
        GroupJoinKey(ev, run.Group, run.InstanceId);
        return ev;
    }

    /// Why an open use ends before its cast (\a why), with where its user and the puller stand.
    void EmitGivenUp(Order const& order, Player const* user, Player const* puller, Run const& run, char const* why)
    {
        BoonRow("given_up", user, run).UInt("order_id", order.Id).UInt("spawn", order.Boon.SpawnId).Str("why", why).UInt("attackers", user->getAttackers().size())
            .Real("yd", user->GetExactDist2d(order.Boon.X, order.Boon.Y)).Real("puller_yd", puller ? puller->GetExactDist2d(order.Boon.X, order.Boon.Y) : -1.0f)
            .UInt("walk_ms", order.Boon.WalkMs).Emit();
    }

    /// The living members of \a group on \a map.
    std::vector<Player*> LivingOn(Group* group, Map const* map)
    {
        std::vector<Player*> out;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map && member->IsAlive())
                out.push_back(member);
        return out;
    }

    Creature* LiveCreature(Map* map, GateSpawn const& spawn)
    {
        return spawn.Type == 2 && map ? map->GetCreatureBySpawnId(spawn.Key & 0xFFFFFFFFFFFFFFull) : nullptr;
    }

    /// Whether \a boon belongs to the kill \a step.
    bool OfStep(DungeonBoon const& boon, BotGuideStep const* step)
    {
        if (!step || step->Action != BotGuideAction::Kill)
            return false;
        std::vector<uint32> const entries = step->NpcEntries();
        return boon.BossEntry == step->NpcId || std::find(entries.begin(), entries.end(), boon.BossEntry) != entries.end();
    }

    /// Whether the ways members go by a spawn are looked at again (`Gates.BoonPassMs`): each look walks a path and every creature of the map.
    bool LooksAtWays(Run& run, uint32 now)
    {
        constexpr uint32 LookMs = 500;
        if (run.Gates.BoonPassMs && getMSTimeDiff(run.Gates.BoonPassMs, now) < LookMs)
            return false;
        run.Gates.BoonPassMs = now ? now : 1;
        return true;
    }

    /// The place a member uses a boon of \a step from during the chained gather under way: the party stand, or the members' wait
    /// point, whichever the boon's spawn stands beside (`BotDungeonPrepRules::BoonAnchorOf`), once no route creature that is not
    /// fighting is by the spawn or on the user's walk. None: no such spawn is clear.
    std::optional<Position> StandWalkClear(BotInstanceController& controller, Map* map, Run& run, BotGuideStep const* step,
        std::vector<DungeonBoon> const& boons, std::vector<Player*> const& living)
    {
        using BotDungeonPrepRules::BoonAnchor;
        for (DungeonBoon const& boon : boons)
        {
            if (!OfStep(boon, step) || std::none_of(living.begin(), living.end(), [&](Player const* member) { return !member->HasAura(boon.Aura); }))
                continue;
            auto const built = run.Gates.BoonSpawns.find((uint64(boon.UseType) << 56) | boon.Entry);
            if (built == run.Gates.BoonSpawns.end())
                continue;
            for (GateSpawn const& spawn : built->second)
            {
                if (run.Gates.BoonGaveUp.count(spawn.Key))
                    continue;
                BoonAnchor const anchor = BotDungeonPrepRules::BoonAnchorOf(run.Chain.StandPos.GetExactDist2d(spawn.X, spawn.Y),
                    run.Chain.ChainWait.GetExactDist2d(spawn.X, spawn.Y), BOON_STAND_YARDS);
                if (anchor == BoonAnchor::None)
                    continue;
                Creature* const live = LiveCreature(map, spawn);
                if (live && (!live->IsAlive() || !live->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK)))
                    continue;
                Player* user = nullptr;
                bool userMeets = false;
                float userYd = 0.0f;
                for (Player* const member : living)
                {
                    if (BotIds::IsRealPlayer(member) || !StandUser(controller, run, boon, member, live) || !BoonCanUse(boon, member, live))
                        continue;
                    bool const meets = BoonMeets(boon, member, live);
                    float const yd = std::hypot(spawn.X - member->GetPositionX(), spawn.Y - member->GetPositionY());
                    if (BotDungeonPrepRules::BoonUserBetter(meets, yd, user != nullptr, userMeets, userYd))
                    {
                        user = member;
                        userMeets = meets;
                        userYd = yd;
                    }
                }
                if (user && !BotPullApproachOrders::RouteGuard(user, run, spawn.X, spawn.Y, spawn.Z))
                    return anchor == BoonAnchor::Stand ? run.Chain.StandPos : run.Chain.ChainWait;
            }
        }
        return std::nullopt;
    }

    /// Whether the run is at a chained gather's party stand the boon may be used from: latched by
    /// `BotDungeonPrepRules::BoonStandLatches`, it holds while that chain's gather or fight lasts.
    bool AtStand(BotInstanceController& controller, Map* map, Run& run, BotGuideStep const* step, std::vector<DungeonBoon> const& boons,
        std::vector<Player*> const& living)
    {
        if (run.Wipe || run.Ending || (!run.Chain.ChainGathering && !run.Chain.ChainFighting))
        {
            run.Gates.BoonStandChain = 0;
            return false;
        }
        if (run.Chain.ChainGathering && run.Chain.StandKind == BotPullChainOrders::ChainStandKind::Party
            && run.Gates.BoonStandChain != run.Chain.ChainId)
        {
            std::optional<Position> const clear = StandWalkClear(controller, map, run, step, boons, living);
            if (BotDungeonPrepRules::BoonStandLatches(run.Chain.StandAtMs != 0, run.Chain.ChainWait.GetExactDist2d(run.Chain.StandPos),
                BOON_STAND_WAIT_YARDS, clear.has_value()))
            {
                run.Gates.BoonStandChain = run.Chain.ChainId;
                run.Gates.BoonStandPos = clear.value_or(run.Chain.StandPos);
            }
        }
        return run.Gates.BoonStandChain && run.Gates.BoonStandChain == run.Chain.ChainId;
    }

    /// The yards a second the puller goes on along its gather, its pulls on the way included.
    constexpr float GATHER_ON_YDS = 6.0f;

    /// Whether the place where the gather under way stands is known: the party's stand, or the place the guide gives the puller.
    bool StandKnown(Run const& run)
    {
        return run.Chain.ChainGathering && (run.Chain.StandKind == BotPullChainOrders::ChainStandKind::Party || run.Chain.TankPlace);
    }

    /// Where the party goes from a boon used during a gather: its stand when it is known, else the puller.
    Position OnTo(Run const& run, Player const* puller)
    {
        return StandKnown(run) ? run.Chain.StandPos : puller->GetPosition();
    }

    /// Whether \a member uses \a boon at \a spawn on its way while \a puller goes on: it passes the spawn, or, while the puller draws a gather, the
    /// spawn lies a short way off its walk to where that stands (`BotDungeonPrepRules::BoonDetourPays`). The tagger draws its own creatures then.
    bool GoesBy(Run const& run, DungeonBoon const& boon, GateSpawn const& spawn, Player* member, Player const* puller, bool meets)
    {
        float const yd = std::hypot(spawn.X - member->GetPositionX(), spawn.Y - member->GetPositionY());
        bool const attacked = !member->getAttackers().empty();
        bool const missed = run.Gates.BoonPassMissed == spawn.Key;
        if (BotDungeonPrepRules::BoonOnTheWay(true, true, yd, attacked, missed))
            return true;
        if (attacked || missed || member->GetGUID() == run.Chain.Tagger || !BotPullApproachOrders::DrawsGather(puller)
            || !WalkKeepsHealer(member, puller, spawn.X, spawn.Y))
            return false;
        Position const on = OnTo(run, puller);
        return BotDungeonPrepRules::BoonDetourPays(yd, on.GetExactDist2d(spawn.X, spawn.Y), on.GetExactDist2d(member), member->GetSpeed(MOVE_RUN),
            float(BoonCastMs(boon) + (meets ? 0 : BOON_FORM_MS)) / 1000.0f);
    }

    /// The living member of \a run that uses \a boon at \a spawn on its way while \a puller goes on (`GoesBy`), or null: one that meets the use now
    /// before one that takes the form first, the nearer among equals. No creature that waits is on its way there.
    Player* PassingUser(BotInstanceController& controller, Run& run, DungeonBoon const& boon, GateSpawn const& spawn, Creature* live,
        std::vector<Player*> const& living, Player const* puller)
    {
        Player* user = nullptr;
        bool userMeets = false;
        float best = 0.0f;
        for (Player* const member : living)
        {
            // One that must take the boon's form first counts: its order names the form spell.
            if (BotIds::IsRealPlayer(member) || !StandUser(controller, run, boon, member, live) || BotCrossOrders::IsCrossing(member)
                || !BoonCanUse(boon, member, live) || LeavesFight(member, spawn.X, spawn.Y) || !BotGateOrders::FitForErrand(member, spawn.X, spawn.Y)
                || BotGateOrders::OnErrand(controller, run, member))
                continue;
            bool const meets = BoonMeets(boon, member, live);
            if (!GoesBy(run, boon, spawn, member, puller, meets))
                continue;
            float const yd = std::hypot(spawn.X - member->GetPositionX(), spawn.Y - member->GetPositionY());
            if (BotDungeonPrepRules::BoonUserBetter(meets, yd, user != nullptr, userMeets, best))
            {
                user = member;
                userMeets = meets;
                best = yd;
            }
        }
        return user && !BotPullApproachOrders::WalkGuard(user, spawn.X, spawn.Y, spawn.Z, true) ? user : nullptr;
    }

    /// The open boon order of \a party (one at a time), or null.
    Order* OpenOfParty(BotOrder::Board& board, ObjectGuid party)
    {
        for (Order const& order : std::as_const(board).Of(OrderKind::Boon))
            if (order.Party == party && BotOrder::IsOpen(order.State))
                return board.Find(order.Id);
        return nullptr;
    }

    /// The party's boon decision of \a run (the run's `Gates.Boon*` state): whether it needs the boon of its current
    /// guide step before its next pull, read from the puller. \a needGone: no boon of the step is needed any more.
    bool Decide(BotInstanceController& controller, Map* map, Run& run, BotGuideStep const* step, Group* group, Player* puller,
        uint32 now, Order const* open, bool& needGone)
    {
        // A fetch under way goes on through the puller's pulls and fights.
        bool const acting = open && open->State == OrderState::Fired;
        Player* fetcher = open && open->Boon.Fetch ? ObjectAccessor::GetPlayer(map, open->Bot) : nullptr;
        bool const fetching = fetcher && fetcher->IsAlive();
        run.Gates.BoonActive = false;
        run.Gates.BoonAtStand = false;
        run.Gates.BoonFetch = false;
        run.Gates.BoonPassing = false;
        needGone = false;
        // At a chained gather's party stand beside the spawn a member uses the boon in the fight; elsewhere the puller
        // walks the party to it between pulls.
        std::vector<DungeonBoon> const boons = BotBoonOrders::CopyDungeonBoons(run.MapId);
        std::vector<Player*> const living = LivingOn(group, map);
        bool const atStand = AtStand(controller, map, run, step, boons, living) && !fetching;
        // The keystone start holds the party at the Font: the boon is decided once the run goes on.
        // While the puller draws a gather to its stand, from its walk to the first creature on, a member goes by a spawn on its way there.
        bool const pullerFights = puller && BotPrepOrders::FightsForErrand(run, puller);
        bool const passes = !fetching && !atStand && puller && (pullerFights || BotPullApproachOrders::DrawsGather(puller)) && !run.Chain.StandAtMs
            && BotBoonOrders::OnRoute(puller, run);
        if (!run.Guided || !puller || (!fetching && (!puller->IsAlive() || (pullerFights && !atStand && !passes)))
            || BotKeystoneOrders::Starting(run))
            return false;
        if (!step || step->Action != BotGuideAction::Kill)
        {
            needGone = true;
            return false;
        }
        std::vector<uint32> const entries = step->NpcEntries();
        needGone = true;
        for (DungeonBoon const& boon : boons)
        {
            if (boon.BossEntry != step->NpcId && std::find(entries.begin(), entries.end(), boon.BossEntry) == entries.end())
                continue;

            // Needed while a living member lacks the aura, or holds it under the refresh time.
            uint32 lacking = 0;
            for (Player* const member : living)
            {
                Aura const* const aura = member->GetAura(boon.Aura);
                if (!aura || (boon.RefreshS && aura->GetDuration() >= 0 && uint32(aura->GetDuration()) < boon.RefreshS * 1000))
                    ++lacking;
            }
            if (!lacking)
                continue;
            needGone = false;

            uint64 const entryKey = (uint64(boon.UseType) << 56) | boon.Entry;
            auto built = run.Gates.BoonSpawns.find(entryKey);
            if (built == run.Gates.BoonSpawns.end())
            {
                std::vector<GateSpawn> spawns;
                uint8 const type = boon.UseType == 2 ? 2 : 1;
                for (BotSpawnIndex::Spawn const& row : (type == 2 ? BotSpawnIndex::Creatures() : BotSpawnIndex::GameObjects()).Of(boon.Entry))
                    if (row.Map == run.MapId)
                        spawns.push_back({ (uint64(type) << 56) | row.SpawnId, type, boon.Entry, 0, row.X, row.Y, row.Z });
                built = run.Gates.BoonSpawns.emplace(entryKey, std::move(spawns)).first;
            }

            auto const spent = [&](GateSpawn const& sp)
            {
                if (run.Gates.BoonGaveUp.count(sp.Key))
                    return true;
                uint64 const spawnId = sp.Key & 0xFFFFFFFFFFFFFFull;
                if (sp.Type == 2)
                {
                    if (Creature* live = map->GetCreatureBySpawnId(spawnId))
                        if (!live->IsAlive() || !live->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
                            return true;
                }
                else if (GameObject* live = map->GetGameObjectBySpawnId(spawnId))
                    if (!live->isSpawned() || live->HasFlag(GO_FLAG_NOT_SELECTABLE))
                        return true;
                return false;
            };

            if (atStand)
            {
                // The usable spawn nearest the stand, within its reach: a member of the stand walks to it in the fight.
                Position const& stand = run.Gates.BoonStandPos;
                GateSpawn const* pick = nullptr;
                float pickYd = BOON_STAND_YARDS;
                for (GateSpawn const& sp : built->second)
                    if (float const yd = std::hypot(sp.X - stand.GetPositionX(), sp.Y - stand.GetPositionY()); !spent(sp) && yd <= pickYd)
                    {
                        pick = &sp;
                        pickYd = yd;
                    }
                if (!pick)
                    continue;
                Creature* const live = LiveCreature(map, *pick);
                bool able = false;
                for (Player* const member : living)
                    if (StandUser(controller, run, boon, member, live) && BoonCanUse(boon, member, live))
                        able = true;
                if (!able)
                    continue;
                if (run.Gates.BoonCur != pick->Key)
                {
                    BoonRow("pick", puller, run).UInt("boss", boon.BossEntry).UInt("use_entry", boon.Entry)
                            .UInt("spawn", pick->Key & 0xFFFFFFFFFFFFFFull).UInt("aura", boon.Aura).UInt("refresh_s", boon.RefreshS)
                            .UInt("lacking", lacking).Str("at", "stand").UInt("chain", run.Gates.BoonStandChain).Real("stand_yd", pickYd)
                            .Real("yd", std::hypot(pick->X - puller->GetPositionX(), pick->Y - puller->GetPositionY())).Emit();
                    run.Gates.BoonCur = pick->Key;
                    run.Gates.BoonBestMs = now ? now : 1;
                }
                run.Gates.BoonGuard.Clear();
                run.Gates.BoonActive = true;
                run.Gates.BoonAtStand = true;
                run.Gates.BoonStepOrder = step->Order;
                run.Gates.BoonPick = boon;
                run.Gates.BoonSpawn = *pick;
                run.Gates.BoonLacking = lacking;
                return true;
            }

            if (passes)
            {
                if (!LooksAtWays(run, now))
                    return false;
                for (GateSpawn const& sp : built->second)
                {
                    Player* const user = spent(sp) ? nullptr : PassingUser(controller, run, boon, sp, LiveCreature(map, sp), living, puller);
                    if (!user)
                        continue;
                    if (run.Gates.BoonCur != sp.Key)
                        BoonRow("pick", puller, run).UInt("boss", boon.BossEntry).UInt("use_entry", boon.Entry)
                            .UInt("spawn", sp.Key & 0xFFFFFFFFFFFFFFull).UInt("aura", boon.Aura).UInt("lacking", lacking).Str("at", "passing")
                            .Str("walker", user->GetName()).Real("yd", std::hypot(sp.X - user->GetPositionX(), sp.Y - user->GetPositionY())).Emit();
                    run.Gates.BoonCur = sp.Key;
                    run.Gates.BoonBestMs = now ? now : 1;
                    run.Gates.BoonActive = true;
                    run.Gates.BoonFetch = true;
                    run.Gates.BoonPassing = true;
                    run.Gates.BoonStepOrder = step->Order;
                    run.Gates.BoonPick = boon;
                    run.Gates.BoonSpawn = sp;
                    run.Gates.BoonLacking = lacking;
                    return true;
                }
                continue;
            }

            GateSpawn const* pick = nullptr;
            GateSpawn const* nearest = nullptr;
            float nearestYd = 0.0f;
            uint32 usable = 0;
            for (GateSpawn const& sp : built->second)
            {
                if (spent(sp))
                    continue;
                ++usable;
                if (sp.Key == run.Gates.BoonCur)
                    pick = &sp;
                float const yd = std::hypot(sp.X - puller->GetPositionX(), sp.Y - puller->GetPositionY());
                if (!nearest || yd < nearestYd)
                {
                    nearest = &sp;
                    nearestYd = yd;
                }
            }
            // The fetch under way ends with its own spawn: another one is judged by its distance and the walk there.
            if (!pick && fetching)
                continue;
            if (!pick)
                pick = nearest;
            if (!pick)
                continue;

            // A member of the run able to use it: else the party is not walked to it.
            Creature* const live = LiveCreature(map, *pick);
            bool able = false;
            for (Player* const member : living)
                if (controller.HasMember(member->GetGUID()) && BoonCanUse(boon, member, live))
                    able = true;
            if (!able)
            {
                if (run.Gates.BoonLogged.insert(entryKey).second)
                    BoonRow("skip", puller, run).UInt("boss", boon.BossEntry).UInt("use_entry", boon.Entry)
                        .UInt("aura", boon.Aura).Str("reason", "none_can_use").Emit();
                continue;
            }

            // The member that fetches it alone: the use's own order of preference among the members that may leave the puller.
            bool fetch = fetching;
            if (!fetching)
            {
                fetcher = nullptr;
                bool fetcherMeets = false;
                float fetcherYd = 0.0f;
                for (Player* const member : living)
                {
                    if (BotIds::IsRealPlayer(member) || !StandUser(controller, run, boon, member, live) || !BoonCanUse(boon, member, live)
                        || !BotGateOrders::FitForErrand(member, pick->X, pick->Y) || !WalkKeepsHealer(member, puller, pick->X, pick->Y))
                        continue;
                    bool const meets = BoonMeets(boon, member, live);
                    float const d = std::hypot(pick->X - member->GetPositionX(), pick->Y - member->GetPositionY());
                    if (BotDungeonPrepRules::BoonUserBetter(meets, d, fetcher != nullptr, fetcherMeets, fetcherYd))
                    {
                        fetcher = member;
                        fetcherMeets = meets;
                        fetcherYd = d;
                    }
                }
                bool const onRoute = BotBoonOrders::OnRoute(puller, run);
                float const pullerYd = std::hypot(pick->X - puller->GetPositionX(), pick->Y - puller->GetPositionY());
                if (BotDungeonPrepRules::BoonLeftOnRoute(onRoute, fetcher != nullptr, pullerYd, BotDungeonPrepRules::FETCH_YARDS))
                    continue;
                fetch = BotDungeonPrepRules::BoonFetchedAlone(onRoute, fetcher != nullptr);
            }

            // A member walks there alone only past no living creature: the nearest spawn it reaches so, else the boon is left.
            if (fetch && !fetching)
            {
                constexpr uint32 FetchJudgeMs = 2000;
                if (!run.Gates.BoonFetchMs || getMSTimeDiff(run.Gates.BoonFetchMs, now) >= FetchJudgeMs)
                {
                    run.Gates.BoonFetchMs = now ? now : 1;
                    run.Gates.BoonFetchKey = 0;
                    std::vector<GateSpawn const*> spawns;
                    for (GateSpawn const& sp : built->second)
                        if (!spent(sp) && WalkKeepsHealer(fetcher, puller, sp.X, sp.Y))
                            spawns.push_back(&sp);
                    std::sort(spawns.begin(), spawns.end(), [fetcher](GateSpawn const* a, GateSpawn const* b)
                        { return fetcher->GetExactDist2dSq(a->X, a->Y) < fetcher->GetExactDist2dSq(b->X, b->Y); });
                    float gatherX = 0.0f, gatherY = 0.0f;
                    double const gatherInSec = BotLustOrders::GatherInSec(controller, run.Group, now, gatherX, gatherY);
                    for (GateSpawn const* const sp : spawns)
                    {
                        float const fetchYd = fetcher->GetExactDist2d(sp->X, sp->Y);
                        // It is judged again once that gather is over.
                        if (!BotDungeonPrepRules::BoonBackForGather(fetchYd, std::hypot(sp->X - gatherX, sp->Y - gatherY),
                            fetcher->GetSpeed(MOVE_RUN), gatherInSec))
                            break;
                        if (!BotDungeonPrepRules::BoonWorthFetch(fetchYd))
                        {
                            if (run.Gates.BoonFarLogged.insert(sp->Key).second)
                                BoonRow("skip", puller, run).UInt("boss", boon.BossEntry).UInt("use_entry", boon.Entry).UInt("aura", boon.Aura)
                                    .UInt("spawn", sp->Key & 0xFFFFFFFFFFFFFFull).Str("reason", "far").Str("walker", fetcher->GetName())
                                    .Real("yd", fetchYd).Emit();
                            break;
                        }
                        Unit const* const guard = BotPullApproachOrders::WalkGuard(fetcher, sp->X, sp->Y, sp->Z);
                        if (!guard)
                        {
                            run.Gates.BoonFetchKey = sp->Key;
                            break;
                        }
                        if (run.Gates.BoonLogged.insert(sp->Key).second)
                            BoonRow("skip", puller, run).UInt("boss", boon.BossEntry).UInt("use_entry", boon.Entry).UInt("aura", boon.Aura)
                                .UInt("spawn", sp->Key & 0xFFFFFFFFFFFFFFull).Str("reason", guard == fetcher ? "no_path" : "guarded")
                                .Str("walker", fetcher->GetName()).UInt("guard_entry", guard->GetEntry()).Str("guard", guard->GetName()).Emit();
                    }
                }
                pick = nullptr;
                for (GateSpawn const& sp : built->second)
                    if (sp.Key == run.Gates.BoonFetchKey)
                        pick = &sp;
                if (!pick)
                    continue;
            }

            Player* const walker = fetch ? fetcher : puller;
            float const yd = std::hypot(pick->X - walker->GetPositionX(), pick->Y - walker->GetPositionY());
            if (run.Gates.BoonCur != pick->Key)
            {
                run.Gates.BoonCur = pick->Key;
                run.Gates.BoonBest = yd;
                run.Gates.BoonBestMs = now ? now : 1;
                BoonRow("pick", puller, run).UInt("boss", boon.BossEntry).UInt("use_entry", boon.Entry)
                    .UInt("spawn", pick->Key & 0xFFFFFFFFFFFFFFull).UInt("aura", boon.Aura).UInt("refresh_s", boon.RefreshS)
                    .UInt("lacking", lacking).UInt("usable", usable).Str("at", fetch ? "fetch" : "walk").Str("walker", walker->GetName())
                    .Real("yd", yd).Emit();
            }
            else
            {
                // The stall clock runs only while the puller walks to the spawn: the route's pulls and fights in between,
                // a link crossing and the user's own part do not spend it.
                bool const paused = acting || (fetch
                    ? !fetching || fetcher->IsInCombat()
                    : BotCrossOrders::IsCrossing(puller) || !run.Gates.BoonActMs || getMSTimeDiff(run.Gates.BoonActMs, now) > 2000);
                if (yd < run.Gates.BoonBest - 1.0f || paused)
                {
                    run.Gates.BoonBest = fetch && !fetching ? yd : std::min(yd, run.Gates.BoonBest);
                    run.Gates.BoonBestMs = now ? now : 1;
                }
                else if (yd > BOON_ARRIVE_YARDS && getMSTimeDiff(run.Gates.BoonBestMs, now) >= BOON_STALL_MS)
                {
                    run.Gates.BoonGaveUp.insert(pick->Key);
                    run.Gates.BoonCur = 0;
                    BoonRow("use", puller, run).Str("result", "gave_up").Str("reason", "stalled")
                        .UInt("boss", boon.BossEntry).UInt("use_entry", boon.Entry).UInt("spawn", pick->Key & 0xFFFFFFFFFFFFFFull)
                        .Real("best_yd", run.Gates.BoonBest).Emit();
                    return Decide(controller, map, run, step, group, puller, now, open, needGone);
                }
            }

            // A route creature by the spawn or on the walk to it is the route's to pull first, in route order: the boon
            // waits (its stall clock paused) and the route's pulls go on.
            if (Creature* const guard = fetching ? nullptr
                : BotPullApproachOrders::RouteGuard(walker, run, pick->X, pick->Y, pick->Z))
            {
                if (run.Gates.BoonGuard != guard->GetGUID())
                {
                    run.Gates.BoonGuard = guard->GetGUID();
                    BoonRow("wait", puller, run).Str("reason", "route_first").UInt("boss", boon.BossEntry).UInt("use_entry", boon.Entry)
                        .UInt("spawn", pick->Key & 0xFFFFFFFFFFFFFFull).UInt("guard_entry", guard->GetEntry()).Str("guard", guard->GetName())
                        .UInt("guard_spawn", guard->GetSpawnId()).Real("guard_yd", guard->GetExactDist2d(pick->X, pick->Y))
                        .Real("yd", yd).Emit();
                }
                run.Gates.BoonBestMs = now ? now : 1;
                return false;
            }
            run.Gates.BoonGuard.Clear();

            run.Gates.BoonActive = true;
            run.Gates.BoonFetch = fetch;
            run.Gates.BoonStepOrder = step->Order;
            run.Gates.BoonPick = boon;
            run.Gates.BoonSpawn = *pick;
            run.Gates.BoonLacking = lacking;
            return true;
        }
        return false;
    }
}

bool BotBoonOrders::OnRoute(Player* puller, Run& run)
{
    return BotPullerOrders::RunRoute(puller, run) != nullptr;
}

void BotBoonOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller.OrderBoard();
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Run* const runPtr = controller.FindRun(groupGuid);
        if (!runPtr)
            continue;
        Run& run = *runPtr;
        Group* const group = sGroupMgr->GetGroupByGUID(run.Group);
        if (!group || map->GetId() != run.MapId)
            continue;
        Player* const puller = ObjectAccessor::GetPlayer(map, run.Tank);

        // A use executed or refused by its user is a try of the spawn; the spawn is given up after its tries.
        for (Order const& view : std::as_const(board).Of(OrderKind::Boon))
        {
            if (view.Party != run.Group || view.Boon.Counted)
                continue;
            if (view.State == OrderState::Issued && BotOrder::Diff(now, view.IssuedMs) > int64(ORDER_ACK_MS))
            {
                Order* const order = board.Find(view.Id);
                board.SetState(*order, OrderState::Refused, Reason::Unknown, now);
            }
            bool const tried = view.Boon.FiredMs || view.State == OrderState::Missed;
            if (!tried && !BotOrder::IsFailed(view.State))
                continue;
            Order* const order = board.Find(view.Id);
            order->Boon.Counted = true;
            // A cast a hit broke is begun again at once.
            bool const broken = view.State == OrderState::Missed && view.Boon.FiredMs && view.Why == Reason::NoOutcome;
            run.Gates.BoonRetryMs = now + (view.State == OrderState::Fired || broken ? 0 : BOON_RETRY_MS);
            if (!tried)
                continue;
            uint32 const tries = ++run.Gates.BoonTries[view.Boon.SpawnKey];
            if (tries >= BOON_MAX_TRIES)
            {
                run.Gates.BoonGaveUp.insert(view.Boon.SpawnKey);
                if (run.Gates.BoonCur == view.Boon.SpawnKey)
                    run.Gates.BoonCur = 0;
                if (Player* const user = ObjectAccessor::GetPlayer(map, view.Bot))
                    BoonRow("use", user, run).Str("result", "gave_up").UInt("boss", view.Boon.BossEntry)
                        .Str("use_type", view.Boon.UseType == 1 ? "gameobject" : "creature").UInt("use_entry", view.TargetEntry)
                        .UInt("spawn", view.Boon.SpawnId).UInt("aura", view.Boon.Aura).UInt("tries", tries).Emit();
            }
        }

        Order* open = OpenOfParty(board, run.Group);
        // A member that dies on its way to the boon does not hold it: another use is ordered.
        if (open && open->Boon.Fetch)
            if (Player const* const user = ObjectAccessor::GetPlayer(map, open->Bot); !user || !user->IsAlive())
            {
                board.SetState(*open, OrderState::Refused, Reason::Dead, now);
                open = nullptr;
            }
        if (open)
            if (Player const* const user = ObjectAccessor::GetPlayer(map, open->Bot); user && BotDungeonPrepRules::PassingBoonEnds(open->Boon.Passing,
                open->Boon.FiredMs != 0, !user->getAttackers().empty() || run.Chain.StandAtMs != 0, getMSTimeDiff(open->IssuedMs, now), open->Boon.WalkMs))
            {
                EmitGivenUp(*open, user, puller, run, run.Chain.StandAtMs ? "stand" : !user->getAttackers().empty() ? "attacked" : "time");
                board.SetState(*open, OrderState::Cancelled, Reason::WindowClosed, now);
                // One struck on a longer way there has not tried the spawn: it, or another, goes when nothing attacks it.
                if (!open->Boon.Detour || user->getAttackers().empty() || run.Chain.StandAtMs)
                    run.Gates.BoonPassMissed = open->Boon.SpawnKey;
                run.Gates.BoonRetryMs = now + BOON_RETRY_MS;
                open = nullptr;
            }
        bool needGone = false;
        BotGuideStep const* const step = run.Guided ? BotGuideWalkOrders::CurrentGuideStep(run) : nullptr;
        bool const active = Decide(controller, map, run, step, group, puller, now, open, needGone);
        open = OpenOfParty(board, run.Group);
        BotPrepOrders::TrackAway(controller, map, run, puller, now);
        if (!active)
        {
            // Every living member carries the aura: the open use landed; else (a fight, the step moved on) it is withdrawn.
            if (open)
                board.SetState(*open, needGone && open->Boon.FiredMs ? OrderState::Landed : OrderState::Cancelled,
                    needGone ? (open->Boon.FiredMs ? Reason::None : Reason::NeedGone) : Reason::WindowClosed, now);
            BotOrder::EmitChanges(board, map);
            continue;
        }

        GateSpawn const spawn = run.Gates.BoonSpawn;
        if (open && open->Boon.SpawnKey != spawn.Key)
        {
            board.SetState(*open, OrderState::Cancelled, Reason::OtherOrder, now);
            open = nullptr;
        }
        // A use that fired and gave nothing within its settle is missed: the next use is ordered.
        if (open && open->State == OrderState::Fired && getMSTimeDiff(open->Boon.FiredMs, now) >= BOON_SETTLE_MS)
        {
            board.SetState(*open, OrderState::Missed, Reason::NoOutcome, now);
            if (open->Boon.Passing)
                run.Gates.BoonPassMissed = open->Boon.SpawnKey;
            open = nullptr;
        }

        bool const atStand = run.Gates.BoonAtStand;
        if (open && open->Boon.AtStand != atStand)
        {
            board.SetState(*open, OrderState::Cancelled, Reason::OtherOrder, now);
            open = nullptr;
        }
        auto const inFight = [&](Player const* member)
        {
            return member && BotDungeonPrepRules::StandBoonInFight(std::hypot(spawn.X - member->GetPositionX(), spawn.Y - member->GetPositionY()),
                !member->getAttackers().empty());
        };
        if (open && BotDungeonPrepRules::StandBoonEnds(atStand, run.Chain.StandAtMs != 0, open->Boon.FiredMs != 0,
            inFight(ObjectAccessor::GetPlayer(map, open->Bot))))
        {
            board.SetState(*open, OrderState::Cancelled, Reason::WindowClosed, now);
            open = nullptr;
        }
        // A member under way as the party fights turns back; one that set out before the tank began to draw goes on.
        bool const busy = puller && (BotPullApproachOrders::DrawsGather(puller) || BotPrepOrders::FightsForErrand(run, puller));
        // One on its way by the spawn ends by `PassingBoonEnds`.
        if (open && !open->Boon.FiredMs && !open->Boon.Detour)
            if (Player const* const user = ObjectAccessor::GetPlayer(map, open->Bot); user
                && !BotDungeonPrepRules::BoonWayOpen(busy, std::hypot(spawn.X - user->GetPositionX(), spawn.Y - user->GetPositionY()))
                && !BotDungeonPrepRules::FetchGoesOn(open->Boon.Fetch && !open->Boon.Passing, BotPullApproachOrders::DrawsGather(puller),
                    run.Chain.StandAtMs != 0, !user->getAttackers().empty()))
            {
                EmitGivenUp(*open, user, puller, run, "way");
                board.SetState(*open, OrderState::Cancelled, Reason::WindowClosed, now);
                open = nullptr;
            }
        // A creature that waits has come onto the longer way by a spawn (a patrol): the member turns back to the party, and one goes again when the
        // way is clear.
        if (open && !open->Boon.FiredMs && open->Boon.Detour && LooksAtWays(run, now))
            if (Player* const user = ObjectAccessor::GetPlayer(map, open->Bot); user && user->GetExactDist2d(spawn.X, spawn.Y) > BOON_ARRIVE_YARDS
                && BotPullApproachOrders::WalkGuard(user, spawn.X, spawn.Y, spawn.Z, true))
            {
                EmitGivenUp(*open, user, puller, run, "guarded");
                board.SetState(*open, OrderState::Cancelled, Reason::WindowClosed, now);
                run.Gates.BoonRetryMs = now + BOON_RETRY_MS;
                open = nullptr;
            }
        // So does the healer once the puller has gone on out of its reach.
        if (open && !open->Boon.FiredMs && open->Boon.Fetch && !open->Boon.Passing)
            if (Player* const user = ObjectAccessor::GetPlayer(map, open->Bot); user && !WalkKeepsHealer(user, puller, spawn.X, spawn.Y))
            {
                EmitGivenUp(*open, user, puller, run, "puller_out_of_reach");
                board.SetState(*open, OrderState::Cancelled, Reason::WindowClosed, now);
                open = nullptr;
            }
        // Nor does it use one from which its heals do not reach a member that fights.
        if (open && !open->Boon.FiredMs)
            if (Player* const user = ObjectAccessor::GetPlayer(map, open->Bot); user && LeavesFight(user, spawn.X, spawn.Y))
            {
                EmitGivenUp(*open, user, puller, run, "leaves_fight");
                board.SetState(*open, OrderState::Cancelled, Reason::WindowClosed, now);
                run.Gates.BoonRetryMs = now + BOON_RETRY_MS;
                open = nullptr;
            }
        // So does one that harmful effects take the health of, before a spawn out of the healer's reach.
        if (open && !open->Boon.FiredMs)
            if (Player* const user = ObjectAccessor::GetPlayer(map, open->Bot); user && open->Bot != run.Tank
                && std::hypot(spawn.X - user->GetPositionX(), spawn.Y - user->GetPositionY()) > BOON_ARRIVE_YARDS && BotGateOrders::NeedsHealerAt(user, spawn.X, spawn.Y))
            {
                EmitGivenUp(*open, user, puller, run, "harmed");
                board.SetState(*open, OrderState::Cancelled, Reason::WindowClosed, now);
                open = nullptr;
            }
        // At a gather's stand the puller holds the pack where it is: the user walks to the spawn from the stand. A stand's
        // use is ordered before the pack collapses on it; in the fight a member near the spawn that no creature attacks goes on
        // with it, its cast between the hits the timeline has for it. After `STAND_BOON_TRIES` it is ordered again between pulls.
        // Between pulls the user goes ahead of the party so that its cast ends as the puller gets there; a fetcher goes at once.
        bool const fetch = run.Gates.BoonFetch;
        float const pullerYd = puller ? std::hypot(spawn.X - puller->GetPositionX(), spawn.Y - puller->GetPositionY()) : 0.0f;
        auto const tried = run.Gates.BoonTries.find(spawn.Key);
        bool const standSpent = atStand && tried != run.Gates.BoonTries.end() && tried->second >= BotDungeonPrepRules::STAND_BOON_TRIES;
        if (!open && (atStand || puller) && !standSpent && int32(now - run.Gates.BoonRetryMs) >= 0)
        {
            // The user: the member nearest the spawn that meets the use now, else the nearest that knows the form spell.
            DungeonBoon const& boon = run.Gates.BoonPick;
            Creature* const live = LiveCreature(map, spawn);
            Player* user = nullptr;
            bool userMeets = false;
            float best = 0.0f;
            bool const passing = run.Gates.BoonPassing;
            if (passing)
            {
                user = PassingUser(controller, run, boon, spawn, live, LivingOn(group, map), puller);
                userMeets = user && BoonMeets(boon, user, live);
                best = user ? user->GetExactDist2d(spawn.X, spawn.Y) : 0.0f;
            }
            else for (Player* const member : LivingOn(group, map))
            {
                if (!BotDungeonPrepRules::BoonWayOpen(busy, std::hypot(spawn.X - member->GetPositionX(), spawn.Y - member->GetPositionY())))
                    continue;
                if (BotIds::IsRealPlayer(member) || BotCrossOrders::IsCrossing(member) || !controller.HasMember(member->GetGUID())
                    || LeavesFight(member, spawn.X, spawn.Y)
                    || (member->GetGUID() != run.Tank && !BotGateOrders::FitForErrand(member, spawn.X, spawn.Y))
                    || ((atStand || fetch) && !StandUser(controller, run, boon, member, live))
                    || (fetch && !WalkKeepsHealer(member, puller, spawn.X, spawn.Y)) || (atStand && run.Chain.StandAtMs && !inFight(member))
                    || (!atStand && (BotPrepOrders::FightsForErrand(run, member) || BotGateOrders::OnErrand(controller, run, member))))
                    continue;
                bool const meets = BoonMeets(boon, member, live);
                if (!meets && !(boon.FormSpell && member->HasSpell(boon.FormSpell)))
                    continue;
                float const d = std::hypot(spawn.X - member->GetPositionX(), spawn.Y - member->GetPositionY());
                if (BotDungeonPrepRules::BoonUserBetter(meets, d, user != nullptr, userMeets, best))
                {
                    user = member;
                    userMeets = meets;
                    best = d;
                }
            }
            uint32 const useMs = BoonCastMs(boon) + (userMeets ? 0 : BOON_FORM_MS);
            if (user && (atStand || fetch || BotDungeonPrepRules::BoonUserLeaves(pullerYd, best, useMs, puller->GetSpeed(MOVE_RUN), BOON_ARRIVE_YARDS)))
            {
                Order order;
                order.Kind = OrderKind::Boon;
                order.Bot = user->GetGUID();
                order.BotName = user->GetName();
                order.Party = run.Group;
                order.Target = live ? live->GetGUID() : ObjectGuid::Empty;
                order.TargetEntry = boon.Entry;
                order.Spell = userMeets ? 0 : boon.FormSpell;
                order.Boon.BossEntry = boon.BossEntry;
                order.Boon.UseType = spawn.Type;
                order.Boon.SpawnKey = spawn.Key;
                order.Boon.SpawnId = spawn.Key & 0xFFFFFFFFFFFFFFull;
                order.Boon.X = spawn.X;
                order.Boon.Y = spawn.Y;
                order.Boon.Z = spawn.Z;
                order.Boon.Aura = boon.Aura;
                order.Boon.FormSpell = boon.FormSpell;
                order.Boon.Meets = userMeets;
                order.Boon.Try = run.Gates.BoonTries[spawn.Key] + 1;
                order.Boon.Lacking = run.Gates.BoonLacking;
                order.Boon.AtStand = atStand;
                order.Boon.Fetch = fetch;
                order.Boon.Passing = passing;
                order.Boon.Detour = passing && best > BotDungeonPrepRules::PASS_WAY_YARDS;
                order.Boon.WalkMs = uint32(best / std::max(1.0f, user->GetSpeed(MOVE_RUN)) * 1000.0f);
                if (fetch && (!passing || order.Boon.Detour))
                    run.Gates.Away[user->GetGUID()] = now;
                board.Issue(std::move(order), now);
            }
        }
        BotOrder::EmitChanges(board, map);
    }

    board.EraseIf([now](Order const& order)
    {
        return order.Kind == OrderKind::Boon && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
    });
}

bool BotBoonOrders::KeepsSpeed(Player* bot, uint32 cooldownMs)
{
    BotControllerRef const controller = bot && bot->GetMap() && bot->GetMap()->IsDungeon() ? BotControllerRef::OfObject(bot) : BotControllerRef();
    if (!controller)
        return false;
    for (Order const& view : std::as_const(controller->OrderBoard()).Of(OrderKind::Boon))
    {
        if (view.Bot != bot->GetGUID() || !BotOrder::IsOpen(view.State) || view.State == OrderState::Fired)
            continue;
        Run const* const run = controller->FindRun(view.Party);
        Player const* const puller = run ? ObjectAccessor::GetPlayer(bot->GetMap(), run->Tank) : nullptr;
        if (!puller)
            return false;
        float const yd = bot->GetExactDist2d(view.Boon.X, view.Boon.Y);
        float const runYdS = std::max(1.0f, bot->GetSpeed(MOVE_RUN));
        float onYd = OnTo(*run, puller).GetExactDist2d(view.Boon.X, view.Boon.Y);
        // The puller goes on while the bot walks to the boon and uses it.
        if (run->Chain.ChainGathering && !StandKnown(*run))
            onYd += (yd / runYdS + BOON_SETTLE_MS / 1000.0f) * GATHER_ON_YDS;
        onYd = BotPaceOrders::FootYd(bot, onYd);
        return BotDungeonPrepRules::SpeedKeptForWayOn(yd, onYd, runYdS, BOON_SETTLE_MS, cooldownMs);
    }
    return false;
}

bool BotBoonOrders::UsedPassing(BotInstanceController& controller, Run const& run, Player const* member)
{
    Player const* const puller = ObjectAccessor::GetPlayer(member->GetMap(), run.Tank);
    if (!puller || OnTo(run, puller).GetExactDist2d(member) <= BotDungeonPrepRules::FETCH_YARDS)
        return false;
    auto orders = std::as_const(controller.OrderBoard()).Of(OrderKind::Boon);
    return std::any_of(orders.begin(), orders.end(), [&](Order const& order)
        { return order.Bot == member->GetGUID() && order.Party == run.Group && order.Boon.Passing && order.Boon.FiredMs; });
}

bool BotBoonOrders::OnErrand(BotInstanceController& controller, Run const& run, Player const* member)
{
    auto orders = std::as_const(controller.OrderBoard()).Of(OrderKind::Boon);
    return run.Gates.Away.count(member->GetGUID()) && std::any_of(orders.begin(), orders.end(), [&](Order const& order)
        { return order.Bot == member->GetGUID() && order.Party == run.Group && order.Boon.Fetch && (BotOrder::IsOpen(order.State) || order.Boon.FiredMs); });
}

std::optional<Position> BotBoonOrders::WalksTo(BotInstanceController& controller, Run const& run, Player const* member)
{
    for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Boon))
        if (order.Bot == member->GetGUID() && order.Party == run.Group && order.Boon.Fetch && BotOrder::IsOpen(order.State) && order.State != OrderState::Fired)
            return Position(order.Boon.X, order.Boon.Y, order.Boon.Z);
    return std::nullopt;
}

bool BotBoonOrders::HoldsBot(Player const* bot)
{
    if (!bot || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    auto const ordered = [bot]
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return false;
        for (Order const& view : std::as_const(controller->OrderBoard()).Of(OrderKind::Boon))
            if (view.Bot == bot->GetGUID() && (view.Boon.AtStand || view.Boon.Passing || (view.Boon.Fetch && (!bot->IsInCombat() || bot->getAttackers().empty()))) && BotOrder::IsOpen(view.State))
                return view.State != OrderState::Fired ? !GroundWait(view, getMSTime()) : bot->HasUnitState(UNIT_STATE_CASTING);
        return false;
    };
    // A member the recovery holds at its regroup point renews its raid buffs there; the walk to the boon goes on after it. Few turns have
    // an order that holds, so the recovery is asked about for those alone.
    return ordered() && !BotRecoveryOrders::Owns(const_cast<Player*>(bot));
}

bool BotBoonOrders::Execute(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    BotOrder::Board& board = controller.OrderBoard();
    Order* order = nullptr;
    for (Order const& view : std::as_const(board).Of(OrderKind::Boon))
        if (view.Bot == bot->GetGUID() && BotOrder::IsOpen(view.State))
            order = board.Find(view.Id);
    if (!order)
        return false;

    Map* const map = bot->GetMap();
    // What is left of the pack before does not hold the user (`BotPrepOrders::UpdateLeftover`).
    bool const fights = BotPrepOrders::FightsForErrand(run, bot);
    bool const usedInFight = order->Boon.AtStand || order->Boon.Passing || (order->Boon.Fetch && bot->getAttackers().empty());
    bool changed = false;
    auto const finish = [&](bool owns)
    {
        if (changed)
            BotOrder::EmitChanges(board, map);
        return owns;
    };

    if (order->State == OrderState::Issued)
    {
        Reason const refusal = !bot->IsAlive() ? Reason::Dead
            : (fights && !usedInFight) || BotCrossOrders::IsCrossing(bot) ? Reason::Busy : Reason::None;
        board.Ack(order->Id, refusal, now);
        changed = true;
        if (refusal != Reason::None)
            return finish(false);
    }

    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    // The click's cast breaks on movement: the user stands until the cast ends.
    if (order->State == OrderState::Fired)
    {
        if ((!fights || usedInFight) && bot->HasUnitState(UNIT_STATE_CASTING))
        {
            if (ai)
                ai->ClaimMove(MoveOwner::Run, "dungeon_boon_cast", getMSTime() + 1000);
            bot->GetMotionMaster()->MoveIdle();
            bot->StopMoving();
            return finish(true);
        }
        // An enemy's hit broke the cast: the use is over now, not at the end of its settle.
        uint32 castMs = 0;
        for (DungeonBoon const& boon : BotBoonOrders::CopyDungeonBoons(run.MapId))
            if (boon.Entry == order->TargetEntry && boon.UseType == order->Boon.UseType)
                castMs = std::max(castMs, BoonCastMs(boon));
        if (BotDungeonPrepRules::BoonUseBroken(getMSTimeDiff(order->Boon.FiredMs, now), castMs, bot->HasUnitState(UNIT_STATE_CASTING)))
        {
            board.SetState(*order, OrderState::Missed, Reason::NoOutcome, now);
            changed = true;
        }
        return finish(false);
    }

    if ((fights && !usedInFight) || BotCrossOrders::IsCrossing(bot))
        return finish(false);
    if (order->Boon.TryMs && getMSTimeDiff(order->Boon.TryMs, now) < BOON_TRY_MS)
        return finish(!GroundWait(*order, now));
    order->Boon.TryMs = now ? now : 1;

    DungeonBoon boon;
    boon.MapId = run.MapId;
    boon.BossEntry = order->Boon.BossEntry;
    boon.UseType = order->Boon.UseType;
    boon.Entry = order->TargetEntry;
    boon.Aura = order->Boon.Aura;
    boon.FormSpell = order->Boon.FormSpell;
    GateSpawn spawn;
    spawn.Key = order->Boon.SpawnKey;
    spawn.Type = order->Boon.UseType;
    spawn.Entry = order->TargetEntry;
    spawn.X = order->Boon.X;
    spawn.Y = order->Boon.Y;
    spawn.Z = order->Boon.Z;
    Creature* const live = LiveCreature(map, spawn);

    auto const row = [&](char const* result)
    {
        BotEvent ev = BoonRow("use", bot, run);
        ev.Str("result", result).UInt("boss", boon.BossEntry).Str("use_type", spawn.Type == 1 ? "gameobject" : "creature")
            .UInt("use_entry", boon.Entry).UInt("spawn", order->Boon.SpawnId).UInt("aura", boon.Aura).UInt("order_id", order->Id);
        return ev;
    };
    // Whether the walk keeps the feet: one that found no way through lasting ground lets the user fight on, and asks again.
    auto const walk = [&](float x, float y, float z)
    {
        // The summon of the mount it rides there on is a cast.
        if (movementOverridden || (bot->HasUnitState(UNIT_STATE_CASTING) && BotPaceOrders::Rides(bot)))
            return true;
        float wx = x, wy = y, wz = z;
        BotCarryOrders::WaypointRound(bot, x, y, z, wx, wy, wz, "dungeon_boon_use");
        uint32 const holdMaxMs = bot->IsInCombat() ? BotAI::GROUND_HOLD_FIGHT_MS : BotAI::GROUND_HOLD_MAX_MS;
        BotGroundWalk::GroundLeg const leg = ai ? ai->WalkPastGround(wx, wy, wz, "dungeon_boon_use", holdMaxMs) : BotGroundWalk::GroundLeg::Clear;
        if (ai && BotGroundWalk::GivesUp(leg, ai->HeldAtGroundMs(getMSTime()), holdMaxMs))
            return false;
        if (ai)
            ai->ClaimMove(MoveOwner::Run, "dungeon_boon_use", getMSTime() + BOON_WALK_MS);
        if (leg == BotGroundWalk::GroundLeg::Hold)
        {
            if (bot->isMoving())
                bot->StopMoving();
            return true;
        }
        BotSteer::MoveTo(bot, wx, wy, wz, "dungeon_boon_use");
        return true;
    };

    // In the fight the escape takes the user out of ground its use lies in, and the order would send it back.
    bool const waited = order->Boon.GroundMs != 0;
    bool const covered = bot->IsInCombat()
        && BotHazard::GroundAt(bot, BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE), live ? live->GetPositionX() : spawn.X, live ? live->GetPositionY() : spawn.Y);
    order->Boon.GroundMs = covered ? order->Boon.TryMs : 0;
    if (covered != waited)
        row(covered ? "ground_wait" : "ground_clear").Real("yd", std::hypot(spawn.X - bot->GetPositionX(), spawn.Y - bot->GetPositionY())).Emit();
    if (covered)
        return finish(false);

    // The cast begins at the spawn, after the form: a hit projected to land in it would break it. One that comes soon is waited for, before a
    // later one the user fights on. No hit keeps it from the walk there. A use on the way has no later moment: its cast begins at once, and one a hit
    // breaks is begun again.
    if (float const yd = std::hypot(spawn.X - bot->GetPositionX(), spawn.Y - bot->GetPositionY()); !order->Boon.Passing && bot->IsInCombat() && yd <= std::max(BOON_FORM_YARDS, BOON_USE_YARDS))
    {
        using BotDungeonPrepRules::BoonCast;
        bool const meets = BoonMeets(boon, bot, live);
        uint32 const startMs = (yd > BOON_FORM_YARDS ? uint32(yd / std::max(1.0f, bot->GetSpeed(MOVE_RUN)) * 1000.0f) : 0) + (meets ? 0 : BOON_FORM_MS);
        int32 const hitMs = NextHitMs(bot);
        BoonCast const cast = BotDungeonPrepRules::BoonCastOf(hitMs, startMs, BoonCastMs(boon), BOON_HIT_STAND_MS);
        bool const waits = cast == BoonCast::Fight;
        if (waits != (order->Boon.HitMs != 0))
            row(waits ? "hit_wait" : "hit_clear").Real("yd", yd).Int("hit_ms", hitMs).UInt("start_ms", startMs).Emit();
        order->Boon.HitMs = waits ? order->Boon.TryMs : 0;
        if (cast != BoonCast::Go)
            return finish(!waits);
    }

    // Neither the form nor the use is cast from a mount.
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && std::hypot(spawn.X - bot->GetPositionX(), spawn.Y - bot->GetPositionY()) <= BOON_FORM_YARDS)
    {
        BotTravelMgr::Dismount(bot);
        return finish(true);
    }

    if (!BoonMeets(boon, bot, live))
    {
        if (!boon.FormSpell || !bot->HasSpell(boon.FormSpell))
        {
            board.SetState(*order, OrderState::Missed, Reason::NotKnown, now);
            changed = true;
            return finish(false);
        }
        // The user takes the boon's form at the spawn (its own rotation may leave the form on the walk there).
        float const yd = std::hypot(spawn.X - bot->GetPositionX(), spawn.Y - bot->GetPositionY());
        if (yd > BOON_FORM_YARDS)
            return finish(walk(spawn.X, spawn.Y, spawn.Z));
        if (bot->HasUnitState(UNIT_STATE_CASTING))
            return finish(true);
        SpellCastResult const r = bot->CastSpell(bot, boon.FormSpell, CastSpellExtraArgs(TRIGGERED_NONE));
        row("form").UInt("form_spell", boon.FormSpell).UInt("cast_result", uint32(r)).Emit();
        return finish(true);
    }

    // The use spell reaches a few yards: the user walks up to the creature first.
    if (live && bot->GetExactDist2d(live) > BOON_USE_YARDS)
        return finish(walk(live->GetPositionX(), live->GetPositionY(), live->GetPositionZ()));
    if (bot->isMoving())
    {
        bot->StopMoving();
        return finish(true);
    }

    // In the fight the click is the core's spellclick on the creature (the travel hop's use refuses a fight).
    if (bot->IsInCombat())
    {
        bool fit = false, handled = false;
        if (live)
            for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(live->GetEntry()))
            {
                if (!info.IsFitToRequirements(bot, live)
                    || !sConditionMgr->IsObjectMeetingSpellClickConditions(live->GetEntry(), info.spellId, bot, live))
                    continue;
                fit = true;
                handled = live->HandleSpellClick(bot, -1, info.spellId, TRIGGERED_NONE, &info) || handled;
            }
        if (live && live->IsAIEnabled())
            live->AI()->OnSpellClick(bot, handled);
        if (handled)
        {
            order->Boon.FiredMs = now ? now : 1;
            row("used").UInt("tries", order->Boon.Try).Str("at", "stand").Real("hp_pct", bot->GetHealthPct()).Emit();
            board.SetState(*order, OrderState::Fired, Reason::None, now);
        }
        else
        {
            row("refused").Str("reason", !live ? "no_creature" : fit ? "cast_result" : "spellclick_refused").Str("at", "stand")
                .UInt("tries", order->Boon.Try).Real("yd", live ? bot->GetExactDist2d(live) : -1.0f).Emit();
            board.SetState(*order, OrderState::Missed, Reason::Range, now);
        }
        changed = true;
        return finish(true);
    }

    BotTravelMgr::PlanHop plan;
    plan.Kind = spawn.Type == 1 ? 1 : 2;
    plan.HasSrc = true;
    plan.Src = WorldLocation(run.MapId, spawn.X, spawn.Y, spawn.Z, 0.0f);
    plan.RefType = spawn.Type == 1 ? 2 : 1;
    plan.RefId = boon.Entry;
    plan.SpawnId = order->Boon.SpawnId;
    plan.Title = "dungeon boon use";
    WorldLocation walkTo;
    float walkArrive = 0.0f;
    std::string summary;
    BotTravelMgr::HopFailReason reason = BotTravelMgr::HopFailReason::None;
    BotTravelMgr::HopOutcome const outcome = sBotTravelMgr->ExecutePlanHop(bot, plan, walkTo, walkArrive, summary, reason);
    if (outcome == BotTravelMgr::HopOutcome::Wait)
        return finish(true);
    if (outcome == BotTravelMgr::HopOutcome::Walk)
    {
        walk(walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ());
        return finish(true);
    }
    if (outcome == BotTravelMgr::HopOutcome::Executed)
    {
        order->Boon.FiredMs = now ? now : 1;
        row("used").UInt("tries", order->Boon.Try).Str("summary", summary).Emit();
        board.SetState(*order, OrderState::Fired, Reason::None, now);
    }
    else
    {
        row("refused").Str("reason", BotTravelMgr::HopFailReasonName(reason)).UInt("tries", order->Boon.Try).Str("summary", summary)
            .Real("yd", live ? bot->GetExactDist2d(live) : -1.0f).Emit();
        board.SetState(*order, OrderState::Missed, Reason::Range, now);
    }
    changed = true;
    return finish(true);
}

void BotBoonOrders::LoadDungeonBoons(bool reload)
{
    uint32 const rows = BotGateOrders::LoadTable();
    uint32 const passages = BotPassageOrders::LoadTable();

    std::map<uint32, std::vector<DungeonBoon>> freshBoons;
    uint32 boonRows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_BOONS)))
    {
        do
        {
            Field* const fields = result->Fetch();
            DungeonBoon boon;
            boon.MapId = fields[0].GetUInt32();
            boon.BossEntry = fields[1].GetUInt32();
            std::string const type = fields[2].GetString();
            boon.UseType = type == "gameobject" ? 1 : type == "creature" ? 2 : 0;
            boon.Entry = fields[3].GetUInt32();
            boon.Aura = fields[4].GetUInt32();
            boon.RefreshS = fields[5].GetUInt32();
            boon.FormSpell = fields[6].GetUInt32();
            if (!boon.UseType || !boon.Entry || !boon.Aura)
                continue;
            freshBoons[boon.MapId].push_back(boon);
            ++boonRows;
        } while (result->NextRow());
    }

    {
        std::unique_lock<std::shared_mutex> const tablesLock(g_boonsLock);
        g_boons.swap(freshBoons);
    }
    BotEvent("Debug", "startup", "dungeon_gates").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).UInt("boon_rows", boonRows).UInt("passages", passages).Emit();
}

std::vector<BotDungeonBoon> BotBoonOrders::CopyDungeonBoons(uint32 mapId)
{
    std::shared_lock<std::shared_mutex> const tablesLock(g_boonsLock);
    auto const it = g_boons.find(mapId);
    return it == g_boons.end() ? std::vector<DungeonBoon>() : it->second;
}

bool BotBoonOrders::BoonOf(Player* bot, Run& run, BotGuideStep const& step, uint32 now, BotDungeonBoonTarget& out)
{
    if (!run.Gates.BoonActive || run.Gates.BoonAtStand || run.Gates.BoonFetch || run.Gates.BoonStepOrder != step.Order
        || BotPrepOrders::FightsForErrand(run, bot))
        return false;
    run.Walk.GuideProgressMs = now;
    run.Walk.GuideStepMs = now;
    out.Boon = run.Gates.BoonPick;
    out.Spawn = run.Gates.BoonSpawn;
    out.Arrived = std::hypot(out.Spawn.X - bot->GetPositionX(), out.Spawn.Y - bot->GetPositionY()) <= BOON_ARRIVE_YARDS;
    return true;
}

bool BotBoonOrders::BoonWalk(Player* bot, Run& run, BotDungeonBoonTarget const& boon, uint32 now, bool movementOverridden)
{
    run.Gates.BoonActMs = now ? now : 1;
    if (BotCrossOrders::IsCrossing(bot))
        return true;
    BotGateSpawn const& sp = boon.Spawn;
    if (boon.Arrived)
    {
        BotPullerOrders::HoldAnchor(bot, movementOverridden);
        return true;
    }
    if (movementOverridden)
        return true;
    if (BotCrossOrders::TryCross(bot, sp.X, sp.Y, sp.Z, "boon"))
        return true;
    if (BotCrossOrders::TryApproach(bot, sp.X, sp.Y, sp.Z, "boon"))
        return true;
    if (DungeonMoveNeedsIssue(bot) || !run.Gates.BoonMoveMs || getMSTimeDiff(run.Gates.BoonMoveMs, now) >= 2000)
    {
        run.Gates.BoonMoveMs = now ? now : 1;
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_boon"))
            BotSteer::MoveTo(bot, sp.X, sp.Y, sp.Z, "dungeon_boon");
    }
    return true;
}
