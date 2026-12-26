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

#include "BotPositionOrders.h"
#include "BotAI.h"
#include "BotDropPlan.h"
#include "BotEncounter.h"
#include "BotEncounterCover.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotPositionPlanner.h"
#include "BotRotationMgr.h"
#include "BotTankOrders.h"
#include "AreaTrigger.h"
#include "Creature.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "MoveSpline.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include <algorithm>
#include <list>
#include <tuple>
#include <utility>

namespace
{
    /// How far from a member of the party a walk-out caster is looked for.
    constexpr float BOT_POSITION_SEARCH_YD = 150.0f;
    /// The pair stands are planned this often.
    constexpr uint32 BOT_POSITION_PAIR_PLAN_MS = 500;

    /// The pair stand of \a policy (`stand between`) for one party: each melee member (and each tank, when both bosses
    /// hold their ground) whose victim is one of the two bosses gets a `Stand` order of role `Pair` at a spot that reaches
    /// both, a little apart from the others along the bosses' line; a member's spot stands while it still passes
    /// (`BotAI::PairSpotUsable`). While the bosses stand apart or move, the open pair orders are cancelled{need_gone}.
    void PlanPairStands(BotInstanceController& controller, ObjectGuid party, BotEncounter::Policy const& policy, Player* anchor,
        std::vector<Player*> const& members, uint32 now, std::vector<BotPositionPlan::Order>& out)
    {
        using BotOrder::Order;
        Creature* a = nullptr;
        Creature* b = nullptr;
        for (Creature* const boss : BotEncounter::EngagedBosses(anchor, policy))
        {
            if (boss->GetEntry() == policy.StandPair.BossA)
                a = boss;
            else if (boss->GetEntry() == policy.StandPair.BossB)
                b = boss;
        }
        bool const pair = a && b && a->IsAlive() && b->IsAlive() && !a->isMoving() && !b->isMoving()
            && a->GetExactDist2d(b) - a->GetCombatReach() - b->GetCombatReach() <= policy.StandPair.GapYd;
        BotOrder::Board& board = controller.OrderBoard();
        if (!pair)
        {
            std::vector<uint64> ids;
            for (Order const& order : board.Of(BotOrder::OrderKind::Stand))
                if (order.Party == party && order.Position.Role == BotOrder::PositionRole::Pair && BotOrder::IsOpen(order.State))
                    ids.push_back(order.Id);
            for (uint64 const id : ids)
                if (Order* const order = board.Find(id))
                    board.SetState(*order, BotOrder::OrderState::Cancelled, BotOrder::Reason::NeedGone, now);
            return;
        }
        bool const tanksToo = BotAI::BossHoldsItsGround(a) && BotAI::BossHoldsItsGround(b);
        std::vector<Player*> eligible;
        for (Player* const player : members)
        {
            if (!player->IsAlive() || !sBotMgr->IsBotLoggedIn(player->GetGUID()))
                continue;
            if (sBotLfgMgr->IsPartyTank(player) ? !tanksToo : BotAI::ResolveCombatPosture(player) != BotAI::CombatPosture::Melee)
                continue;
            Unit const* const victim = player->GetVictim();
            if (victim != a && victim != b)
                continue;
            eligible.push_back(player);
        }
        std::sort(eligible.begin(), eligible.end(), [](Player const* x, Player const* y) { return x->GetGUID() < y->GetGUID(); });
        BotPositionPlan::Lane const lane = controller.PositionLane();
        BotPositionPlan::Config const config;
        for (std::size_t i = 0; i < eligible.size(); ++i)
        {
            Player* const player = eligible[i];
            Order const* const current = lane.StandOf(player->GetGUID());
            bool const samePair = current && current->Position.Role == BotOrder::PositionRole::Pair
                && ((current->Target == a->GetGUID() && current->Position.Other == b->GetGUID())
                    || (current->Target == b->GetGUID() && current->Position.Other == a->GetGUID()));
            if (samePair && current->State != BotOrder::OrderState::Missed
                && BotAI::PairSpotUsable(player, a, b, current->Position.X, current->Position.Y, current->Position.Z))
                continue;
            float const lateral = (float(i % 5) - 2.0f) * 1.5f;
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (!BotAI::ChoosePairSpot(player, a, b, lateral, x, y, z))
                continue;
            Order order;
            order.Kind = BotOrder::OrderKind::Stand;
            order.Bot = player->GetGUID();
            order.BotName = player->GetName();
            order.Party = party;
            order.Target = a->GetGUID();
            order.TargetEntry = a->GetEntry();
            order.Position.Role = BotOrder::PositionRole::Pair;
            order.Position.Other = b->GetGUID();
            order.Position.X = x;
            order.Position.Y = y;
            order.Position.Z = z;
            order.Position.ToleranceYd = 4.0f;
            order.Position.TravelYd = player->GetExactDist2d(x, y);
            uint32 const walkMs = uint32(order.Position.TravelYd / std::max(player->GetSpeed(MOVE_RUN), 1.0f) * 1000.0f) + config.StandSlackMs;
            order.Position.DeadlineMs = now + std::clamp(walkMs, config.StandMinMs, config.StandMaxMs);
            order.Position.Slot = uint8(i);
            order.Position.Of = uint8(eligible.size());
            out.push_back(std::move(order));
        }
    }
}

namespace
{
    // The outer-edge search of a drop_edge bearer's floor: rays round the bearer, sampled along the floor.
    constexpr uint32 EDGE_RAYS = 24;
    constexpr float EDGE_STEP_YD = 2.0f;
    constexpr float EDGE_CLIMB_YD = 2.0f;       // a step up or down the floor's surface takes, at most
    constexpr float EDGE_LOOKAHEAD_YD = 80.0f;  // past a drop, a floor at its height this near makes it a gap (a hole across the floor), not the edge
    constexpr float EDGE_BACK_YD = 2.5f;        // the spot stands this far inside the edge
    // A drop is the areatrigger nearest the bearer's last place within this, not attached to a unit, and found within
    // DROP_WATCH_MS of the aura's end.
    constexpr float DROP_FIND_YD = 4.0f;
    constexpr uint32 DROP_WATCH_MS = 3000;
    constexpr int32 DROP_END_MS = 2000;         // an aura last seen with this little left ended by expiring

    /// Spots on the outer edge of \a bearer's floor within \a reachYd: along each ray the last floor point before the floor
    /// drops away, when no floor at that height follows within EDGE_LOOKAHEAD_YD (a hole or a gap in the floor is no edge).
    std::vector<std::pair<float, float>> FloorOuterEdge(Player* bearer, float reachYd)
    {
        std::vector<std::pair<float, float>> out;
        Map* const map = bearer->GetMap();
        PhaseShift const& phaseShift = bearer->GetPhaseShift();
        float const x0 = bearer->GetPositionX();
        float const y0 = bearer->GetPositionY();
        for (uint32 ray = 0; ray < EDGE_RAYS; ++ray)
        {
            float const angle = 2.0f * float(M_PI) * float(ray) / float(EDGE_RAYS);
            float const dx = std::cos(angle);
            float const dy = std::sin(angle);
            float z = bearer->GetPositionZ();
            float lastYd = 0.0f;
            bool dropped = false;
            for (float yd = EDGE_STEP_YD; yd <= reachYd + EDGE_BACK_YD; yd += EDGE_STEP_YD)
            {
                float const h = map->GetHeight(phaseShift, x0 + dx * yd, y0 + dy * yd, z + EDGE_CLIMB_YD + 1.0f, true, 10.0f);
                if (h <= INVALID_HEIGHT || std::abs(h - z) > EDGE_CLIMB_YD)
                {
                    dropped = true;
                    break;
                }
                z = h;
                lastYd = yd;
            }
            if (!dropped || lastYd < EDGE_BACK_YD + EDGE_STEP_YD)
                continue;
            bool gap = false;
            for (float yd = lastYd + 2.0f * EDGE_STEP_YD; yd <= lastYd + EDGE_LOOKAHEAD_YD && !gap; yd += EDGE_STEP_YD)
            {
                float const h = map->GetHeight(phaseShift, x0 + dx * yd, y0 + dy * yd, z + 3.0f, true, 6.0f);
                gap = h > INVALID_HEIGHT && std::abs(h - z) <= 3.0f;
            }
            if (gap)
                continue;
            float const spotYd = lastYd - EDGE_BACK_YD;
            out.emplace_back(x0 + dx * spotYd, y0 + dy * spotYd);
        }
        return out;
    }

    /// The live drops of the drop_edge aura \a aura cast by \a caster: its areatriggers of the learned drop spell.
    std::vector<BotPositionPlan::SpreadNeed::Drop> LiveDrops(BotPositionBoard const& board, Unit* caster, uint32 aura)
    {
        std::vector<BotPositionPlan::SpreadNeed::Drop> out;
        auto const learned = board.DropSpells.find(aura);
        if (!caster || learned == board.DropSpells.end())
            return out;
        for (AreaTrigger* const trigger : caster->GetAreaTriggers(learned->second))
            out.push_back({ trigger->GetPositionX(), trigger->GetPositionY(), trigger->GetMaxSearchRadius() });
        return out;
    }

    /// The drop_edge auras that ended since the last plan: the areatrigger their expiry left at the bearer names the drop
    /// spell (learned once per aura spell).
    void LearnDrops(BotPositionBoard& board, Map* map, uint32 now)
    {
        for (auto it = board.DropWatches.begin(); it != board.DropWatches.end();)
        {
            BotPositionBoard::DropWatch const& watch = it->second;
            if (watch.SeenMs == now)
            {
                ++it;
                continue;
            }
            bool done = getMSTimeDiff(watch.SeenMs, now) > DROP_WATCH_MS || watch.RemainingMs > DROP_END_MS
                || board.DropSpells.contains(watch.Aura);
            if (!done)
                if (Unit* const caster = map->GetCreature(watch.Caster))
                {
                    AreaTrigger const* best = nullptr;
                    float bestYd = DROP_FIND_YD;
                    for (AreaTrigger* const trigger : caster->GetAreaTriggers([](AreaTrigger const* at) { return !at->HasAreaTriggerFlag(AreaTriggerFieldFlags::Attached); }))
                        if (float const yd = trigger->GetExactDist2d(watch.X, watch.Y); yd <= bestYd)
                        {
                            best = trigger;
                            bestYd = yd;
                        }
                    if (best)
                    {
                        board.DropSpells[watch.Aura] = best->GetSpellId();
                        TC_LOG_INFO("bots", "Bot drop_edge: aura {} leaves areatrigger spell {} ({:.1f} yd from its bearer's last place)",
                            watch.Aura, best->GetSpellId(), bestYd);
                        done = true;
                    }
                }
            if (done)
            {
                board.DropEdges.erase(it->first);
                it = board.DropWatches.erase(it);
            }
            else
                ++it;
        }
    }

    /// The arena's floor in cells: what is reached from (\a fromX, \a fromY) without a step higher than the floor's climb.
    void ReadFloor(Player const* anchor, BotEncounter::ArenaRule const& arena, float fromX, float fromY, float fromZ, BotDropPlan::Floor& floor)
    {
        floor = BotDropPlan::Floor();
        floor.Side = 2 * int32(std::ceil(arena.Radius / floor.StepYd)) + 1;
        floor.X0 = arena.X - floor.StepYd * float(floor.Side / 2);
        floor.Y0 = arena.Y - floor.StepYd * float(floor.Side / 2);
        floor.Cells.assign(std::size_t(floor.Side * floor.Side), 0);
        int32 const startI = int32(std::lround((fromX - floor.X0) / floor.StepYd));
        int32 const startJ = int32(std::lround((fromY - floor.Y0) / floor.StepYd));
        if (startI < 0 || startJ < 0 || startI >= floor.Side || startJ >= floor.Side)
            return;
        std::vector<float> height(floor.Cells.size(), INVALID_HEIGHT);
        std::vector<std::pair<int32, int32>> open{ { startI, startJ } };
        height[std::size_t(startJ * floor.Side + startI)] = fromZ;
        floor.Cells[std::size_t(startJ * floor.Side + startI)] = 1;
        while (!open.empty())
        {
            auto const [i, j] = open.back();
            open.pop_back();
            float const z = height[std::size_t(j * floor.Side + i)];
            for (auto const& [di, dj] : { std::pair<int32, int32>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
            {
                int32 const ni = i + di;
                int32 const nj = j + dj;
                if (ni < 0 || nj < 0 || ni >= floor.Side || nj >= floor.Side || floor.At(ni, nj))
                    continue;
                BotDropPlan::Point const at = floor.CentreOf(ni, nj);
                if (std::hypot(at.X - arena.X, at.Y - arena.Y) > arena.Radius)
                    continue;
                float const h = anchor->GetMap()->GetHeight(anchor->GetPhaseShift(), at.X, at.Y, z + EDGE_CLIMB_YD + 1.0f, true, 10.0f);
                if (h <= INVALID_HEIGHT || std::abs(h - z) > EDGE_CLIMB_YD)
                    continue;
                height[std::size_t(nj * floor.Side + ni)] = h;
                floor.Cells[std::size_t(nj * floor.Side + ni)] = 1;
                open.emplace_back(ni, nj);
            }
        }
    }

    /// The spots of the drops of \a snapshot from \a from on that are placed together and have no order yet (`BotDropPlan`).
    void PlaceDrops(BotInstanceController& controller, BotPositionPlan::Lane const& lane, BotEncounter::Policy const& policy, Creature const* boss,
        std::vector<Player*> const& members, BotPositionPlan::Snapshot& snapshot, std::size_t from)
    {
        // A drop no spot is found for is planned again until this long after the aura landed; then its bearer chooses.
        constexpr int32 DROP_PLAN_MS = 400;
        constexpr int32 DROP_REACTION_MS = 600;         // the order, the path and the turns
        constexpr float DROP_HEAL_MARGIN_YD = 3.0f;     // inside the healer's reach by this much
        constexpr float DROP_BOSS_STAND_YD = 6.0f;      // from a tank at the guide's spot to its boss
        constexpr float DROP_KEEP_WEIGHT = 2.0f;
        constexpr float DROP_AHEAD_YD = 14.0f;          // the cover's throw and a drop's touch past it, round each place the fight moves to
        constexpr float DROP_AHEAD_WEIGHT = 4.0f;
        constexpr float DROP_LANE_YD = 24.0f;           // past its tank the cover's leap and the throw end about this far from the boss
        constexpr float DROP_LANE_HALF_YD = 7.0f;

        std::vector<BotPositionPlan::SpreadNeed*> todo;
        for (std::size_t i = from; i < snapshot.Spreads.size(); ++i)
            if (BotPositionPlan::SpreadNeed& need = snapshot.Spreads[i]; need.Together && need.ElapsedMs <= DROP_PLAN_MS
                && sBotMgr->IsBotLoggedIn(need.Bearer) && !lane.AreaOrderOf(need.Bearer, need.Bearer, need.CastId))
                todo.push_back(&need);
        if (todo.empty() || !boss)
            return;
        BotHazard::CarriedArea carried;
        Player* healer = nullptr;
        Player* tank = nullptr;
        for (Player* const member : members)
            if (member->IsAlive())
            {
                if (!healer && sBotRotationMgr->IsPartyHealer(member))
                    healer = member;
                if (!tank && sBotLfgMgr->IsPartyTank(member))
                    tank = member;
            }

        uint32 const startMs = getMSTime();
        BotPositionBoard& board = controller.PositionBoard();
        if (board.Floor.Cells.empty() || board.FloorX != policy.Arena.X || board.FloorY != policy.Arena.Y)
        {
            ReadFloor(tank ? tank : members.front(), policy.Arena, boss->GetPositionX(), boss->GetPositionY(), boss->GetPositionZ(), board.Floor);
            board.FloorX = policy.Arena.X;
            board.FloorY = policy.Arena.Y;
        }

        BotDropPlan::Need need;
        std::vector<Player*> bearers;
        std::vector<Player*> anchors;
        std::vector<ObjectGuid> placed;
        uint32 gatherEntry = 0;
        for (BotPositionPlan::SpreadNeed const* const spread : todo)
        {
            auto const found = std::find_if(members.begin(), members.end(), [spread](Player const* member) { return member->GetGUID() == spread->Bearer; });
            if (found == members.end() || !BotHazard::GetCarriedArea(*found, carried))
                return;
            Player* const bearer = *found;
            gatherEntry = carried.Row->GatherEntry;
            need.AreaYd = std::max(need.AreaYd, spread->AreaYd + DEFAULT_PLAYER_COMBAT_REACH);
            BotDropPlan::Bearer of;
            of.At = { bearer->GetPositionX(), bearer->GetPositionY() };
            of.ReachYd = bearer->GetSpeed(MOVE_RUN) * float(std::max(spread->RemainingMs - DROP_REACTION_MS, 0)) / 1000.0f;
            Player* const other = bearer == healer ? tank : healer;
            if (other && other != bearer)
            {
                of.HasAnchor = true;
                of.Anchor = { other->GetPositionX(), other->GetPositionY() };
                of.AnchorYd = std::max(sBotRotationMgr->HealRange(healer) - DROP_HEAL_MARGIN_YD, 5.0f);
            }
            bearers.push_back(bearer);
            anchors.push_back(of.HasAnchor ? other : nullptr);
            placed.push_back(bearer->GetGUID());
            need.Bearers.push_back(std::move(of));
        }
        for (std::size_t i = from; i < snapshot.Spreads.size(); ++i)
            if (BotPositionPlan::SpreadNeed const& spread = snapshot.Spreads[i]; spread.Together)
                if (BotOrder::Order const* const order = lane.AreaOrderOf(spread.Bearer, spread.Bearer, spread.CastId); order && BotOrder::IsOpen(order->State))
                {
                    need.Members.push_back({ order->Position.X, order->Position.Y });
                    placed.push_back(spread.Bearer);
                }
        for (Player const* const member : members)
            if (member->IsAlive() && std::find(placed.begin(), placed.end(), member->GetGUID()) == placed.end())
            {
                need.Members.push_back({ member->GetPositionX(), member->GetPositionY() });
                // One that walks stands at the end of its way as the areas land.
                if (member->movespline->Initialized() && !member->movespline->Finalized())
                {
                    G3D::Vector3 const end = member->movespline->FinalDestination();
                    need.Members.push_back({ end.x, end.y });
                }
            }
        BotHazard::CreatureReachRow const* const reach = BotHazard::GetCreatureReach(gatherEntry);
        std::list<Creature*> standing;
        boss->GetCreatureListWithEntryInGrid(standing, gatherEntry, BOT_POSITION_SEARCH_YD);
        for (Creature const* const creature : standing)
            if (creature->IsAlive())
            {
                need.TouchYd = std::max(need.TouchYd, reach->CentreYd(creature, bearers.front()));
                need.Standing.push_back({ creature->GetPositionX(), creature->GetPositionY() });
            }

        // The ground the fight needs: the melee ring round the boss where it stands and where the guide has it held, and with a cover the
        // way out behind its tank there.
        float const ringYd = bearers.front()->GetMeleeRange(boss);
        BotDropPlan::Point const at = { boss->GetPositionX(), boss->GetPositionY() };
        need.Keep.push_back({ at, ringYd, DROP_KEEP_WEIGHT });
        if (tank)
        {
            BotAI const* const tankAI = dynamic_cast<BotAI const*>(tank->GetAI());
            BotEncounter::CoverStand const* const stand = tankAI ? tankAI->CoverStandOf(boss->GetGUID()) : nullptr;
            float const side = stand ? stand->Bearing : BotEncounter::CoverSide(at.X, at.Y, policy.Arena.X, policy.Arena.Y, tank->GetPositionX(),
                tank->GetPositionY(), BotEncounter::CoverWalk(policy.TankAts, boss->GetEntry()));
            BotDropPlan::Point next = at;
            if (stand)
                next = { stand->BossX, stand->BossY };
            else if (BotTankAt::Rule const* const spot = BotTankAt::Pick(policy.TankAts, boss->GetEntry(), boss->GetHealthPct(), {}))
                std::tie(next.X, next.Y) = BotEncounter::CoverPlace(spot->X, spot->Y, side, DROP_BOSS_STAND_YD);
            need.Keep.push_back({ next, ringYd, DROP_KEEP_WEIGHT });
            if (!policy.Covers.empty())
                need.Lanes.push_back({ next, side, DROP_LANE_YD, DROP_LANE_HALF_YD });
            // A drop lies there for two of the caster's cycles, and the fight walks on meanwhile: the guide's places still to come stay free too.
            for (auto const& [x, y] : BotEncounter::CoverPlacesAhead(policy.TankAts, boss->GetEntry(), boss->GetHealthPct(), side))
                need.Keep.push_back({ { x, y }, DROP_AHEAD_YD, DROP_AHEAD_WEIGHT });
        }

        std::vector<BotDropPlan::Spot> const spots = BotDropPlan::PlanUsable(board.Floor, need, BotDropPlan::Config(),
            [&](std::size_t b, BotDropPlan::Point spot) { return BotAI::DropSpotUsable(bearers[b], anchors[b], gatherEntry, spot.X, spot.Y); });
        uint32 found = 0;
        for (std::size_t b = 0; b < spots.size(); ++b)
            if (spots[b].Found)
            {
                ++found;
                todo[b]->HasPlace = true;
                todo[b]->PlaceX = spots[b].At.X;
                todo[b]->PlaceY = spots[b].At.Y;
            }
        TC_LOG_INFO("bots", "Bot drops: {} of {} bearers of {} placed together, {} standing, {:.0f}% of the floor free, boss ({:.1f}, {:.1f}), in {} ms",
            found, spots.size(), todo.front()->Spell, need.Standing.size(), 100.0f * BotDropPlan::FreeShare(board.Floor, need.Standing, need.AreaYd),
            at.X, at.Y, getMSTimeDiff(startMs, getMSTime()));
    }
}

namespace BotPositionOrders
{
    bool ZoneServes(Group const* group, WorldObject const& centre)
    {
        // The zones reach 8 yards; the melee stand within 10 more of the tank.
        constexpr float TankWithinYd = 18.0f;
        if (!group)
            return false;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->IsAlive() && member->IsInMap(&centre) && sBotLfgMgr->IsPartyTank(member))
                return member->GetExactDist2d(&centre) <= TankWithinYd;
        return false;
    }

    bool PlansWalkOut(float ruleYd, bool holdsCaster)
    {
        return ruleYd >= BotPositionPlan::Config().FullWalkOutYd || !holdsCaster;
    }

    bool PlansCarriedRow(BotHazard::SpellAreaRow const& row, BotEncounter::Policy const* policy)
    {
        return policy && policy->Carried.Aura != row.TriggerSpellId && (!row.GatherEntry || PlacesTogether(row, policy));
    }

    bool PlacesTogether(BotHazard::SpellAreaRow const& row, BotEncounter::Policy const* policy)
    {
        return policy && policy->Arena.Radius > 0.0f && row.GatherEntry && !row.DropEdge && BotHazard::GetCreatureReach(row.GatherEntry);
    }

    bool SharedArea(uint32 areaSpellId)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(areaSpellId, DIFFICULTY_NONE);
        return info && info->HasAttribute(SPELL_ATTR0_CU_SHARE_DAMAGE);
    }

    void NoteAreaHit(WorldObject* caster, uint32 spellId, Unit* target)
    {
        if (!caster || !target || !caster->GetMap() || !caster->GetMap()->IsDungeon())
            return;
        BotControllerRef const controller = BotControllerRef::OfObject(caster);
        if (!controller)
            return;
        // How far from its expiry an aura's area is taken for the order's landing.
        constexpr int64 LANDING_WINDOW_MS = 1500;
        uint32 const now = getMSTime();
        BotPositionPlan::Lane lane = controller->PositionLane();
        std::vector<std::tuple<uint64, bool, float, float>> hits;
        for (BotOrder::Order const& order : controller->OrderBoard().All())
        {
            if ((order.Kind != BotOrder::OrderKind::Spread && order.Kind != BotOrder::OrderKind::Stack) || order.Position.AreaSpell != spellId
                || !BotOrder::IsOpen(order.State) || std::abs(BotOrder::Diff(now, order.Position.DeadlineMs)) > LANDING_WINDOW_MS)
                continue;
            Player* const bot = ObjectAccessor::GetPlayer(*caster, order.Bot);
            if (!bot)
                continue;
            if (bot == target)
                hits.emplace_back(order.Id, true, bot->GetPositionX(), bot->GetPositionY());
            // A spread's area that reached another member: within the area and both reaches of the bearer.
            else if (order.Kind == BotOrder::OrderKind::Spread
                && bot->GetExactDist2d(target) <= order.Position.AreaYd + bot->GetCombatReach() + target->GetCombatReach())
                hits.emplace_back(order.Id, false, 0.0f, 0.0f);
        }
        for (auto const& [id, onBot, x, y] : hits)
            lane.NoteLanding(id, onBot, x, y);
    }

    std::vector<BotPositionPlan::GatherNeed> GathersDue(BotInstanceController& controller, ObjectGuid party, BotEncounter::Policy const& policy,
        Creature* boss, uint32 alive)
    {
        // A member stands this near the spot its tank holds the boss at, and this far inside the circle round a caster.
        constexpr float TankSpotYd = 10.0f;
        constexpr float CircleInsetYd = 2.0f;
        std::vector<BotPositionPlan::GatherNeed> out;
        if (!boss || (policy.TankAts.empty() && policy.Soaks.empty()))
            return out;
        std::vector<BotTankAt::CastDue> const casts = BotTankOrders::CastsDue(boss);
        auto const add = [&](uint32 spell, float x, float y, float radiusYd, uint32 inMs)
        {
            out.push_back({ party, boss->GetGUID(), boss->GetEntry(), spell, x, y, radiusYd, inMs });
        };
        for (BotTankAt::CastDue const& due : casts)
        {
            if (!due.InMs)
                continue;
            // The cast marks the ground each player stands on as it begins: the floor its tank walks to takes every mark.
            if (BotHazard::LandsAtPlayerSpots(due.Spell))
                for (BotOrder::Order const& order : std::as_const(controller.OrderBoard()).Of(BotOrder::OrderKind::Tank))
                    if (order.Party == party && order.Tank.Role == BotOrder::TankRole::At && order.Target == boss->GetGUID()
                        && order.Spell == due.Spell && BotOrder::IsOpen(order.State))
                        add(due.Spell, order.Tank.X, order.Tank.Y, TankSpotYd, due.InMs);
            // The whole party stands in the circle round the caster as the cast ends.
            for (BotEncounter::SoakRule const& rule : policy.Soaks)
                if (rule.AtCaster && rule.CasterEntry == boss->GetEntry() && rule.CastSpell == due.Spell && rule.Soakers > 1 && rule.Soakers >= alive)
                    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(due.Spell, boss->GetMap()->GetDifficultyID()))
                        add(due.Spell, boss->GetPositionX(), boss->GetPositionY(), std::max(rule.Radius - CircleInsetYd, 1.0f), due.InMs + info->CalcCastTime());
        }
        return out;
    }

    void Plan(BotInstanceController& controller, Map* map)
    {
        BotPositionPlan::Lane lane = controller.PositionLane();
        BotPositionPlan::Config const config;
        BotPositionPlan::Snapshot snapshot;
        snapshot.NowMs = getMSTime();
        std::vector<BotPositionPlan::Order> pairs;
        bool pairPlanned = false;

        for (ObjectGuid const& groupGuid : controller.RunGroups())
        {
            Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
            if (!group)
                continue;
            std::vector<Player*> members;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMap() == map)
                        members.push_back(member);

            // The engaged encounter, read from the first living member in combat near one of its bosses.
            BotEncounter::Policy const* policy = nullptr;
            Player* anchor = nullptr;
            Creature* boss = nullptr;
            for (Player* const member : members)
                if (member->IsAlive() && member->IsInCombat())
                    if (BotEncounter::Policy const* const found = BotEncounter::ActivePolicy(member, &boss))
                    {
                        policy = found;
                        anchor = member;
                        break;
                    }
            // The zones the members stay in while they last.
            std::vector<BotPositionPlan::GatherNeed> zones;
            if (members.size() <= 5)
                for (Player* const member : members)
                    for (uint32 const spell : ZONE_SPELLS)
                        if (AreaTrigger const* const zone = member->GetAreaTrigger(spell); zone && zone->GetDuration() > 0 && ZoneServes(group, *zone))
                            zones.push_back({ groupGuid, ObjectGuid::Empty, 0, spell, zone->GetPositionX(), zone->GetPositionY(), zone->GetMaxSearchRadius(), uint32(zone->GetDuration()) });
            if (!policy && !zones.empty())
            {
                snapshot.Parties.push_back(groupGuid);
                for (BotPositionPlan::GatherNeed const& zone : zones)
                    snapshot.Gathers.push_back(zone);
                for (Player* const player : members)
                {
                    BotPositionPlan::Member member;
                    member.Guid = player->GetGUID();
                    member.Name = player->GetName();
                    member.Party = groupGuid;
                    member.Bot = sBotMgr->IsBotLoggedIn(player->GetGUID());
                    member.Alive = player->IsAlive();
                    member.CanMove = !player->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING);
                    member.Role = sBotLfgMgr->IsPartyTank(player) ? BotOrder::PositionRole::Tank
                        : BotAI::ResolveCombatPosture(player) == BotAI::CombatPosture::Melee ? BotOrder::PositionRole::Melee
                        : BotAI::ResolveCombatPosture(player) == BotAI::CombatPosture::Healer ? BotOrder::PositionRole::Healer : BotOrder::PositionRole::Ranged;
                    member.X = player->GetPositionX();
                    member.Y = player->GetPositionY();
                    member.RunSpeed = player->GetSpeed(MOVE_RUN);
                    member.CombatReach = player->GetCombatReach();
                    snapshot.Members.push_back(std::move(member));
                }
            }
            if (!policy)
                continue;
            BotEncounter::NoGo noGo;
            bool const hasNoGo = BotEncounter::ActiveNoGo(anchor, noGo);
            bool const hasStand = hasNoGo && policy->Stand.BossYd > 0.0f && noGo.Boss && noGo.Boss->IsAlive();

            // The auras on the members whose expiry lands an area the controller places.
            std::size_t const spreadsBefore = snapshot.Spreads.size();
            for (Player* const player : members)
            {
                BotHazard::CarriedArea carried;
                if (!player->IsAlive() || !BotHazard::GetCarriedArea(player, carried) || !PlansCarriedRow(*carried.Row, policy))
                    continue;
                Aura const* const aura = player->GetAura(carried.Row->TriggerSpellId);
                BotPositionPlan::SpreadNeed need;
                need.Party = groupGuid;
                need.Bearer = player->GetGUID();
                need.CastId = carried.AuraCastId;
                if (aura)
                {
                    need.AuraCaster = aura->GetCasterGUID();
                    if (Unit const* const caster = aura->GetCaster(); caster && caster->IsCreature())
                        need.AuraCasterEntry = caster->GetEntry();
                }
                need.Spell = carried.Row->TriggerSpellId;
                need.AreaSpell = carried.Row->AreaSpellId;
                need.AreaYd = carried.Radius;
                need.RemainingMs = carried.RemainingMs;
                need.Stack = SharedArea(carried.Row->AreaSpellId);
                Creature const* const centre = hasStand ? noGo.Boss : boss;
                if (centre)
                {
                    need.HasCentre = true;
                    need.CentreX = centre->GetPositionX();
                    need.CentreY = centre->GetPositionY();
                }
                if (hasNoGo)
                {
                    need.HasNoGo = true;
                    need.NoGoX = noGo.X;
                    need.NoGoY = noGo.Y;
                    need.NoGoRadius = noGo.Radius;
                }
                if (policy->Arena.Radius > 0.0f)
                {
                    need.HasArena = true;
                    need.ArenaX = policy->Arena.X;
                    need.ArenaY = policy->Arena.Y;
                    need.ArenaRadius = policy->Arena.Radius;
                }
                if (carried.Row->DropEdge && aura)
                {
                    need.DropEdge = true;
                    need.ElapsedMs = aura->GetMaxDuration() - aura->GetDuration();
                    BotPositionBoard& board = controller.PositionBoard();
                    board.DropWatches[need.CastId] = { player->GetGUID(), need.AuraCaster, need.Spell, player->GetPositionX(),
                        player->GetPositionY(), need.RemainingMs, snapshot.NowMs };
                    {
                        auto edge = board.DropEdges.find(need.CastId);
                        if (edge == board.DropEdges.end())
                        {
                            float const reachYd = player->GetSpeed(MOVE_RUN)
                                * float(std::max<int32>(need.RemainingMs - int32(config.SpreadReactionMs), 0)) / 1000.0f;
                            edge = board.DropEdges.emplace(need.CastId, FloorOuterEdge(player, reachYd)).first;
                            TC_LOG_INFO("bots", "Bot drop_edge: {} carries aura {}: {} outer-edge spots within {:.1f} yd of ({:.1f}, {:.1f})",
                                player->GetName(), need.Spell, edge->second.size(), reachYd, player->GetPositionX(), player->GetPositionY());
                        }
                        need.Edge = edge->second;
                        need.Drops = LiveDrops(board, aura->GetCaster(), need.Spell);
                    }
                }
                if (PlacesTogether(*carried.Row, policy))
                {
                    need.Together = true;
                    need.ElapsedMs = aura ? aura->GetMaxDuration() - aura->GetDuration() : 0;
                }
                snapshot.Spreads.push_back(need);
            }
            PlaceDrops(controller, lane, *policy, boss, members, snapshot, spreadsBefore);
            // An encounter's stand rule places its ranged and healing members already.
            std::size_t const gathersBefore = snapshot.Gathers.size();
            if (!hasStand)
            {
                uint32 const alive = uint32(std::count_if(members.begin(), members.end(), [](Player const* member) { return member->IsAlive(); }));
                std::vector<BotPositionPlan::GatherNeed> const due = GathersDue(controller, groupGuid, *policy, boss, alive);
                snapshot.Gathers.insert(snapshot.Gathers.end(), due.begin(), due.end());
                for (BotPositionPlan::GatherNeed const& zone : zones)
                    snapshot.Gathers.push_back(zone);
            }
            bool const gathers = snapshot.Gathers.size() != gathersBefore;
            if (!hasStand && policy->WalkOuts.empty() && !policy->StandPair.BossA && snapshot.Spreads.size() == spreadsBefore && !gathers)
                continue;
            snapshot.Parties.push_back(groupGuid);

            Creature* const standBoss = hasStand ? noGo.Boss : boss;
            for (Player* const player : members)
            {
                BotPositionPlan::Member member;
                member.Guid = player->GetGUID();
                member.Name = player->GetName();
                member.Party = groupGuid;
                member.Bot = sBotMgr->IsBotLoggedIn(player->GetGUID());
                member.Alive = player->IsAlive();
                member.CanMove = !player->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING);
                if (sBotLfgMgr->IsPartyTank(player))
                    member.Role = BotOrder::PositionRole::Tank;
                else
                    switch (BotAI::ResolveCombatPosture(player))
                    {
                        case BotAI::CombatPosture::Melee:  member.Role = BotOrder::PositionRole::Melee; break;
                        case BotAI::CombatPosture::Healer: member.Role = BotOrder::PositionRole::Healer; break;
                        default:                           member.Role = BotOrder::PositionRole::Ranged; break;
                    }
                member.X = player->GetPositionX();
                member.Y = player->GetPositionY();
                member.RunSpeed = player->GetSpeed(MOVE_RUN);
                member.CombatReach = player->GetCombatReach();
                if (standBoss)
                    member.MeleeReachYd = player->GetMeleeRange(standBoss);
                if (member.Role != BotOrder::PositionRole::Healer)
                {
                    bool const melee = member.Role != BotOrder::PositionRole::Ranged;
                    if (Unit const* const victim = player->GetVictim(); victim && victim->IsAlive())
                    {
                        member.HasVictim = true;
                        member.VictimX = victim->GetPositionX();
                        member.VictimY = victim->GetPositionY();
                        member.VictimReachYd = melee ? player->GetMeleeRange(victim)
                            : BotAI::PostureReach(player, BotAI::CombatPosture::Ranged) + player->GetCombatReach() + victim->GetCombatReach();
                    }
                    if (!melee && standBoss)
                        member.CentreReachYd = BotAI::PostureReach(player, BotAI::CombatPosture::Ranged) + player->GetCombatReach()
                            + standBoss->GetCombatReach();
                }
                snapshot.Members.push_back(std::move(member));
            }

            if (policy->StandPair.BossA && getMSTimeDiff(controller.PositionBoard().PairPlanMs, snapshot.NowMs) >= BOT_POSITION_PAIR_PLAN_MS)
            {
                pairPlanned = true;
                PlanPairStands(controller, groupGuid, *policy, anchor, members, snapshot.NowMs, pairs);
            }

            if (hasStand)
            {
                BotPositionPlan::StandNeed need;
                need.Party = groupGuid;
                need.Boss = noGo.Boss->GetGUID();
                need.BossEntry = noGo.Boss->GetEntry();
                if (Unit* const victim = BotAI::ThreatVictimOf(noGo.Boss))
                    need.BossVictim = victim->GetGUID();
                need.BossX = noGo.Boss->GetPositionX();
                need.BossY = noGo.Boss->GetPositionY();
                need.BossOrientation = noGo.Boss->GetOrientation();
                need.NoGoX = noGo.X;
                need.NoGoY = noGo.Y;
                need.NoGoRadius = noGo.Radius;
                need.BossYd = policy->Stand.BossYd;
                need.Bearing = policy->Stand.Bearing;
                need.RangedYd = policy->Stand.RangedYd;
                need.HealerYd = policy->Stand.HealerYd;
                need.RangedArc = policy->Stand.RangedArc;
                need.HealerArc = policy->Stand.HealerArc;
                snapshot.Stands.push_back(need);
            }

            for (BotEncounter::WalkOutRule const& rule : policy->WalkOuts)
            {
                std::list<Creature*> found;
                anchor->GetCreatureListWithEntryInGrid(found, rule.CasterEntry, BOT_POSITION_SEARCH_YD);
                for (Creature* const caster : found)
                {
                    if (!caster->IsAlive())
                        continue;
                    Spell const* const spell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL);
                    if (!spell || spell->GetSpellInfo()->Id != rule.CastSpell)
                        continue;
                    Unit* const targetUnit = spell->m_targets.GetUnitTarget();
                    Player* const target = targetUnit ? targetUnit->ToPlayer() : nullptr;
                    if (!target || target->GetGroup() != group || target->GetMap() != map)
                        continue;
                    if (!PlansWalkOut(rule.Yards, BotAI::ThreatVictimOf(caster) == target))
                        continue;
                    BotPositionPlan::WalkOutNeed need;
                    need.Party = groupGuid;
                    need.Caster = caster->GetGUID();
                    need.CasterEntry = caster->GetEntry();
                    need.CastId = spell->m_castId;
                    need.Spell = rule.CastSpell;
                    need.Target = target->GetGUID();
                    need.RuleYd = rule.Yards;
                    need.RemainingMs = spell->GetRemainingCastTime();
                    if (policy->Arena.Radius > 0.0f)
                    {
                        need.HasArena = true;
                        need.ArenaX = policy->Arena.X;
                        need.ArenaY = policy->Arena.Y;
                        need.ArenaRadius = policy->Arena.Radius;
                    }
                    if (hasNoGo)
                    {
                        need.HasNoGo = true;
                        need.NoGoX = noGo.X;
                        need.NoGoY = noGo.Y;
                        need.NoGoRadius = noGo.Radius;
                        need.HasStand = policy->Stand.BossYd > 0.0f;
                        need.StandBearing = policy->Stand.Bearing;
                    }
                    snapshot.WalkOuts.push_back(need);
                }
            }
        }

        LearnDrops(controller.PositionBoard(), map, snapshot.NowMs);
        lane.Sweep(snapshot, config);
        BotPositionPlan::UsableFn const usable = [map](ObjectGuid guid, float x, float y)
        {
            Player* const bot = ObjectAccessor::GetPlayer(map, guid);
            return bot && BotAI::WalkOutSpotUsable(bot, x, y);
        };
        std::vector<BotPositionPlan::Order> orders = BotPositionPlan::PlanWalkOuts(snapshot, lane, config, usable);
        std::vector<BotPositionPlan::Order> areas = BotPositionPlan::PlanSpreads(snapshot, lane, config, usable);
        orders.insert(orders.end(), std::make_move_iterator(areas.begin()), std::make_move_iterator(areas.end()));
        std::vector<BotPositionPlan::Order> stands = BotPositionPlan::PlanStands(snapshot, lane, config);
        std::vector<BotPositionPlan::Order> gathers = BotPositionPlan::PlanGathers(snapshot, lane, config, usable);
        stands.insert(stands.end(), std::make_move_iterator(gathers.begin()), std::make_move_iterator(gathers.end()));
        // A bot given a walk-out, a spread or a stack now holds no stand until it closes.
        std::erase_if(stands, [&orders](BotPositionPlan::Order const& stand)
        {
            return std::any_of(orders.begin(), orders.end(), [&stand](BotPositionPlan::Order const& walkOut) { return walkOut.Bot == stand.Bot; });
        });
        orders.insert(orders.end(), std::make_move_iterator(stands.begin()), std::make_move_iterator(stands.end()));
        // A bot given a walk-out, a spread or a stack holds no pair stand meanwhile.
        std::erase_if(pairs, [&orders](BotPositionPlan::Order const& pair)
        {
            return std::any_of(orders.begin(), orders.end(), [&pair](BotPositionPlan::Order const& other) { return other.Bot == pair.Bot; });
        });
        orders.insert(orders.end(), std::make_move_iterator(pairs.begin()), std::make_move_iterator(pairs.end()));
        if (pairPlanned)
            controller.PositionBoard().PairPlanMs = snapshot.NowMs;
        lane.Commit(snapshot, std::move(orders));
        BotOrder::EmitChanges(controller.OrderBoard(), map);
    }
}
