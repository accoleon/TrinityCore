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

#include "BotPlaceOrders.h"
#include "AreaTrigger.h"
#include "BotAI.h"
#include "BotAIInternal.h"
#include "BotDungeonRun.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotGateOrders.h"
#include "BotHealerReach.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotPaceOrders.h"
#include "BotPerf.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotRecoveryOrders.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotSlowGround.h"
#include "BotSoakOrders.h"
#include "BotSoakPlanner.h"
#include "BotWayOrders.h"
#include "CombatManager.h"
#include "Creature.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <deque>
#include <tuple>

namespace
{
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotPlacePlan::Need;
    using BotPlacePlan::Role;

    constexpr uint32 PLACE_KEEP_MS = 10000;         // a closed order stays on the board this long
    constexpr uint32 PLACE_REFUSED_MS = 10000;      // a refused place is not given again for this long
    constexpr uint32 PLACE_NONE_MS = 250;           // a member that got no place is not planned for again before this
    constexpr uint32 PLACE_UNASKED_MS = 1500;       // an order its member does not take up within this is dropped
    constexpr uint32 PLACE_OUT_MS = 1500;           // out of the healer's reach for this long: a place within it
    constexpr uint32 PLACE_DYING_OUT_MS = 500;      // the same for one that dies without a heal
    constexpr uint32 PLACE_SPEED_AHEAD_MS = 3000;   // the walk a member's speed is read for: a sprint may end within it
    constexpr uint32 PLACE_REACH_BOUND_MS = 6000;   // the longest a walk back into the healer's reach is held
    constexpr uint32 PLACE_SLACK_MS = 1500;         // past the walk's time and the deadline: missed
    constexpr uint32 PLACE_HELD_MS = 6000;          // what a prison holds a member until it is broken
    constexpr float PLACE_TOLERANCE_YD = BotHazard::SPOT_ARRIVED_YD;
    constexpr float PLACE_HEAL_MARGIN_YD = 3.0f;
    constexpr float PLACE_PACK_SLACK_YD = 0.5f;
    constexpr float PLACE_HOME_YD = 40.0f;          // a gather's place farther off than this is left behind
    constexpr float PLACE_EYE_YD = 2.0f;            // the height a sight line is asked at

    Role RoleOf(Player* member)
    {
        if (sBotLfgMgr->IsPartyTank(member))
            return Role::Tank;
        if (sBotRotationMgr->IsPartyHealer(member))
            return Role::Healer;
        return BotAI::ResolveCombatPosture(member) == BotAI::CombatPosture::Melee ? Role::Melee : Role::Ranged;
    }

    BotOrder::PositionRole PositionRoleOf(Role role)
    {
        switch (role)
        {
            case Role::Tank:   return BotOrder::PositionRole::Tank;
            case Role::Healer: return BotOrder::PositionRole::Healer;
            case Role::Melee:  return BotOrder::PositionRole::Melee;
            case Role::Ranged: break;
        }
        return BotOrder::PositionRole::Ranged;
    }

    /// Whether \a member carries a circle that hurts whoever stands near it until its aura ends.
    bool CarriesCircle(Player* member, BotHazard::CarriedArea& carried)
    {
        return BotHazard::GetCarriedArea(member, carried) && carried.Row->Centre == BotHazard::SpellAreaCentre::Bearer
            && !carried.Row->GatherEntry && !carried.Row->DropEdge;
    }

    /// Whether \a member is on its way into a circle the whole party stands in: that walk goes round what lies between.
    bool WalksToPartyCircle(Player* member)
    {
        BotControllerRef const controller = BotControllerRef::OfObject(member);
        if (!controller)
            return false;
        Order const* const order = controller->SoakLane().OpenOrderOf(member->GetGUID());
        return order && BotSoakOrders::IsWholePartyCircle(member, order->Spell);
    }

    /// Whether another order owns the feet of \a member: a gather's wait or draw, the shelter, the recovery, the whole party's circle. A wait point
    /// gives way as the party gathers for a prison (\a musters): it would hold the member there, away from the others.
    bool OwnedElsewhere(Player* member, bool musters)
    {
        return BotRecoveryOrders::Owns(member) || BotShelterOrders::Shelters(member) || BotPullChainOrders::Tagging(member)
            || (!musters && BotPullChainOrders::WaitsForDraw(member)) || BotAI::PartyCircleOf(member) || WalksToPartyCircle(member);
    }

    /// A cast of a creature the party of \a member fights that throws every unit round it away.
    struct ThrowCast
    {
        Unit const* Caster = nullptr;
        float Yd = 0.0f;
        int32 InMs = -1;            // until it lands (below 0: none is cast)
    };

    ThrowCast ThrowOf(Player const* member)
    {
        // A shorter throw parts nobody from the healer.
        constexpr float THROW_MIN_YD = 12.0f;
        ThrowCast found;
        for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
        {
            Unit const* const enemy = reference->GetOther(member);
            Spell const* const cast = enemy && enemy->IsAlive() ? enemy->GetCurrentSpell(CURRENT_GENERIC_SPELL) : nullptr;
            if (!cast || cast->getState() != SPELL_STATE_PREPARING)
                continue;
            float const yd = BotAIDetail::RadialKnockOf(cast->GetSpellInfo()).LevelYd();
            int32 const inMs = std::max(cast->GetTimer(), 0);
            if (yd >= THROW_MIN_YD && (found.InMs < 0 || inMs < found.InMs))
                found = { enemy, yd, inMs };
        }
        return found;
    }

    /// Whether a cast the party of \a member gathers for is still to land: a prison's or a throw.
    bool GathersFor(Player const* member) { return BotPullApproachOrders::MusterMs(member) >= 0 || ThrowOf(member).InMs >= 0; }

    /// The widest circle an enemy of \a member puts on one of the party within \a withinMs, by the timers of its script (0: none does).
    float ComingCircleYd(Player const* member, uint32 withinMs)
    {
        float widest = 0.0f;
        for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
        {
            Unit* const enemy = reference->GetOther(member);
            SmartAI* const ai = enemy && enemy->IsAlive() && enemy->IsCreature() ? dynamic_cast<SmartAI*>(enemy->ToCreature()->AI()) : nullptr;
            if (!ai)
                continue;
            for (SmartScriptHolder const& holder : ai->GetScript()->GetEvents())
                if (holder.GetEventType() == SMART_EVENT_UPDATE_IC && holder.GetActionType() == SMART_ACTION_CAST && holder.timer <= withinMs)
                    if (BotHazard::SpellAreaRow const* const row = BotHazard::CarriedAreaRowOf(holder.action.cast.spell);
                        row && row->Centre == BotHazard::SpellAreaCentre::Bearer && !row->GatherEntry && !row->DropEdge)
                        widest = std::max(widest, row->CountedRadius(std::max(row->AreaYd, BotHazard::GetAreaSpellRadius(row->AreaSpellId, enemy))));
        }
        return widest;
    }

    /// Where \a player's walk has it in \a sec.
    std::pair<float, float> WalkedTo(Player const* player, float sec)
    {
        std::pair<float, float> at{ player->GetPositionX(), player->GetPositionY() };
        float leftYd = sec * player->GetSpeed(MOVE_RUN);
        for (BotWayRules::Step const& step : BotWayOrders::WalkLeft(player))
        {
            float const yd = std::hypot(step.X - at.first, step.Y - at.second);
            if (yd > leftYd)
                return { at.first + (step.X - at.first) * leftYd / yd, at.second + (step.Y - at.second) * leftYd / yd };
            leftYd -= yd;
            at = { step.X, step.Y };
        }
        return at;
    }

    /// The next cast that strikes a wide arc over the whole fight and for which a creature \a member fights goes to a place of its own.
    BotPlacePlan::Arc ArcOf(Player const* member)
    {
        constexpr int64 HORIZON_MS = 8000;      // the walk there is shorter
        constexpr float WIDE_YD = 20.0f;        // a shorter arc is left by a step back
        BotPlacePlan::Arc found;
        for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
        {
            Creature* const enemy = reference->GetOther(member)->ToCreature();
            ScriptedCastTimeline const* const timeline = enemy && enemy->IsAlive() ? dynamic_cast<ScriptedCastTimeline const*>(enemy->AI()) : nullptr;
            if (!timeline)
                continue;
            std::vector<ScriptedCastTimeline::UpcomingCast> casts;
            timeline->GetUpcomingCasts(casts);
            for (ScriptedCastTimeline::UpcomingCast const& cast : casts)
            {
                float const beginSec = float(std::max<int64>(cast.Due.count(), 0)) / 1000.0f;
                if (!cast.From || cast.Due.count() > HORIZON_MS || (found.BeginSec >= 0.0f && found.BeginSec <= beginSec))
                    continue;
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(cast.SpellId, enemy->GetMap()->GetDifficultyID());
                if (!info || info->ConeAngle <= 0.0f)
                    continue;
                for (SpellEffectInfo const& effect : info->GetEffects())
                    if (effect.TargetA.GetSelectionCategory() == TARGET_SELECT_CATEGORY_CONE && effect.CalcRadius(enemy).Max >= WIDE_YD)
                        found = { cast.From->GetPositionX(), cast.From->GetPositionY(), DegToRad(info->ConeAngle) / 2.0f, float(info->CalcCastTime()) / 1000.0f, beginSec };
            }
        }
        return found;
    }

    /// The yards \a member still has to walk toward the place of \a arc to be near enough to leave it.
    float MissingYd(Player const* member, BotPlacePlan::Arc const& arc)
    {
        return member->GetExactDist2d(arc.X, arc.Y) - BotPlacePlan::ArcNearYd(arc, member->GetSpeed(MOVE_RUN), BotPlacePlan::Config());
    }

    /// Whether an open soak order sends \a bot to a circle.
    bool SentToSoak(BotOrder::Board const& board, ObjectGuid bot)
    {
        for (Order const& order : board.Of(OrderKind::Soak))
            if (order.Bot == bot && BotOrder::IsOpen(order.State))
                return true;
        return false;
    }

    /// Whether \a member, a damage dealer no heal reaches where it is, dies there: of the auras on it, or of what strikes it.
    bool DiesUnreached(Player* member, Role part)
    {
        return part != Role::Healer && part != Role::Tank
            && BotHealerReach::Dies(sBotRotationMgr->AuraLossOf(member).LowestPct, member->GetHealthPct(), BotWayOrders::Beset(member), false);
    }

    /// Whether \a member stays where a heal reaches it: harmful auras still take its health, and it is not whole again.
    bool StaysForHeal(Player* member)
    {
        return member->GetHealthPct() < BotHealerReach::STAND_UNTIL_PCT && sBotRotationMgr->AuraLossOf(member).LossPct > 0.0f;
    }

    /// Whether \a order calls its member, which would die without a heal, back into the healer's reach.
    bool CallsDying(Order const& order)
    {
        return order.Position.Dying && std::string(order.Position.Need) == BotPlacePlan::NeedName(Need::Reach);
    }

    Order* OpenOf(BotOrder::Board& board, ObjectGuid bot)
    {
        for (Order& order : board.Of(OrderKind::Place))
            if (order.Bot == bot && BotOrder::IsOpen(order.State))
                return &order;
        return nullptr;
    }

    /// The seconds until \a hazard strikes; below 0 for one that hurts as long as a member stands in it.
    float StrikesInSec(BotHazard::Hazard const& hazard, BotHazard::EscapeShape const& shape)
    {
        if (shape.StrikesInSec >= 0.0f)
            return shape.StrikesInSec;
        if (hazard.LandsAtMs)
            return float(std::max<int64>(hazard.LandsAtMs - int64(GameTime::GetGameTimeMS()), 0)) / 1000.0f;
        if (hazard.Frontal && !hazard.Moving && hazard.Turn == 0.0f)
            if (Unit* const caster = hazard.Source ? hazard.Source->ToUnit() : nullptr)
                if (Spell const* const cast = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                    return float(std::max(cast->GetTimer(), 0)) / 1000.0f;
        return -1.0f;
    }

    /// Whether \a order's place is still outside the shapes of \a query.
    bool StillGood(BotHazard::EscapeQuery const& query, float x, float y)
    {
        BotHazard::EscapeQuery kept = query;
        kept.HasVictim = false;
        kept.Clearance = BotHazard::CLOSE_SPOT_CLEARANCE - 0.1f;
        return BotHazard::IsEscapeSpotSafe(kept, x, y);
    }

    void Close(BotOrder::Board& board, Order& order, OrderState state, Reason why, uint32 now)
    {
        board.SetState(order, state, why, now);
    }
}

bool BotPlaceOrders::LandsLateForArc(Player const* bot, float x, float y, float flightSec)
{
    BotPlacePlan::Arc arc = ArcOf(bot);
    if (arc.BeginSec < 0.0f)
        return false;
    // What the flight takes of the cast is lost for the way out.
    float const leadSec = arc.BeginSec - flightSec;
    arc.CastSec += std::min(leadSec, 0.0f);
    float const speed = std::max(bot->GetSpeed(MOVE_RUN), 1.0f);
    float const missingYd = std::hypot(x - arc.X, y - arc.Y) - BotPlacePlan::ArcNearYd(arc, speed, BotPlacePlan::Config());
    return missingYd > std::max(leadSec, 0.0f) * speed;
}

void BotPlaceOrders::PlanParty(BotInstanceController& controller, ObjectGuid groupGuid, Party& party, Player* asker, Need need, uint32 now)
{
    BotPerf::Scope const perfScope(BotPerf::Id::PlacePlan);
    Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
    if (!group || group->isRaidGroup())
        return;
    Map* const map = asker ? asker->GetMap() : nullptr;
    std::vector<Player*> players;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource())
            if (member->IsInWorld() && member->IsAlive() && member->GetInstanceId() == controller.GetInstanceId() && (!map || member->GetMap() == map)
                && players.size() < BotPlacePlan::MAX_MEMBERS)
                players.push_back(member);
    if (players.empty())
        return;

    BotOrder::Board& board = controller.OrderBoard();
    std::erase_if(party.RefusedPlaces, [now](Refused const& place) { return getMSTimeDiff(place.Ms, now) > PLACE_REFUSED_MS; });

    auto const* const run = controller.FindRun(groupGuid);
    BotPlacePlan::Config const config;
    BotPlacePlan::Party plan;
    int32 const musterMs = BotPullApproachOrders::MusterMs(players.front());
    plan.MusterInSec = musterMs < 0 ? -1.0f : float(musterMs) / 1000.0f;
    // The prisons hold the members for some seconds: the circles that come until they are broken count.
    if (musterMs >= 0)
        plan.ComingYd = ComingCircleYd(players.front(), uint32(musterMs) + PLACE_HELD_MS);
    ThrowCast const thrown = musterMs < 0 ? ThrowOf(players.front()) : ThrowCast();
    if (thrown.InMs >= 0)
        plan.Thrown = { thrown.Caster->GetPositionX(), thrown.Caster->GetPositionY(), thrown.Yd, float(thrown.InMs) / 1000.0f };
    bool const gathers = musterMs >= 0 || thrown.InMs >= 0;
    plan.Coming = ArcOf(players.front());
    std::vector<BotHazard::SlowArea> const slows = BotHazard::SlowingGround(asker ? asker : players.front(), BotHazard::SEARCH_RANGE);
    for (BotHazard::SlowArea const& slow : slows)
        plan.Slows.push_back({ slow.X, slow.Y, slow.Radius, slow.RunShare });
    std::vector<std::vector<BotHazard::Hazard>> seen(players.size());
    std::vector<BotAIDetail::VictimHold> holds(players.size());
    Player* healer = nullptr;
    Player* tank = nullptr;
    for (std::size_t i = 0; i < players.size(); ++i)
    {
        Player* const player = players[i];
        BotPlacePlan::Member member;
        member.Guid = player->GetGUID();
        member.Part = RoleOf(player);
        member.FightsInMelee = BotAI::ResolveCombatPosture(player) == BotAI::CombatPosture::Melee;
        if (member.Part == Role::Healer && !healer)
            healer = player;
        if (member.Part == Role::Tank)
            tank = player;
        member.X = player->GetPositionX();
        member.Y = player->GetPositionY();
        member.Speed = BotPaceOrders::SpeedOver(player, PLACE_SPEED_AHEAD_MS);
        // The planner slows the walk itself where it leads over such ground.
        for (BotHazard::SlowArea const& slow : slows)
            if (player->HasAura(slow.AuraSpellId))
            {
                member.Speed /= slow.RunShare;
                break;
            }
        member.CombatReach = player->GetCombatReach();
        member.CanMove = !player->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING);
        member.Asks = player == asker && need == Need::Hazard;
        member.Ordered = sBotMgr->IsBotLoggedIn(player->GetGUID()) && player->IsInCombat() && (player == asker || !OwnedElsewhere(player, gathers));
        member.Sent = SentToSoak(std::as_const(board), member.Guid);
        if (Order const* const order = OpenOf(board, member.Guid))
        {
            member.HasGoal = true;
            member.GoalX = order->Position.X;
            member.GoalY = order->Position.Y;
        }
        else if (BotAI const* const ai = dynamic_cast<BotAI const*>(player->GetAI()))
            member.HasGoal = ai->GetHazardSpot(member.GoalX, member.GoalY) || ai->GetCarriedSpot(member.GoalX, member.GoalY);
        // The tank steps out of a danger to the side nearer to the place it brought its gather to, and so back to it.
        if (run && run->Tank == member.Guid && run->Chain.ChainFighting && player->GetExactDist2d(run->Chain.StandPos) <= PLACE_HOME_YD)
        {
            member.HasHome = true;
            member.HomeX = run->Chain.StandPos.GetPositionX();
            member.HomeY = run->Chain.StandPos.GetPositionY();
        }
        // A member on its way somewhere (a gather's stand, its target) goes on there after the step out.
        if (!member.HasGoal && player->movespline->Initialized() && !player->movespline->Finalized())
        {
            G3D::Vector3 const end = player->movespline->FinalDestination();
            member.HasWay = true;
            member.WayX = end.x;
            member.WayY = end.y;
        }
        for (Refused const& place : party.RefusedPlaces)
            if (place.Bot == member.Guid)
                member.Refused.emplace_back(place.X, place.Y);
        if (BotHazard::CarriedArea carried; CarriesCircle(player, carried))
            member.CarriedYd = carried.Radius;

        BotAIDetail::VictimHold& hold = holds[i];
        hold = BotAIDetail::GetVictimHold(player);
        member.HasArena = BotAI::ResolveBossArena(player, hold.Has ? hold.Victim : nullptr, member.ArenaX, member.ArenaY, member.ArenaRadius);
        if (hold.Has)
        {
            member.HasVictim = true;
            member.VictimX = hold.Victim->GetPositionX();
            member.VictimY = hold.Victim->GetPositionY();
            member.KeepsVictim = hold.Ordered;
            bool const melee = member.FightsInMelee;
            member.VictimReachYd = melee ? player->GetMeleeRange(hold.Victim) - PLACE_PACK_SLACK_YD
                : BotAI::PostureReach(player, BotAI::ResolveCombatPosture(player)) + player->GetCombatReach() + hold.Victim->GetCombatReach();
            if (Unit const* const struck = hold.Victim->GetVictim(); struck && struck != player)
            {
                member.HasVictimFacing = true;
                member.VictimFacing = hold.Victim->GetOrientation();
            }
            if (melee)
                for (auto const& [guid, reference] : player->GetCombatManager().GetPvECombatRefs())
                    if (Unit const* const enemy = reference->GetOther(player); enemy && enemy->IsAlive() && enemy != hold.Victim && player->IsValidAttackTarget(enemy))
                        member.Pack.push_back({ enemy->GetPositionX(), enemy->GetPositionY(), player->GetMeleeRange(enemy) - PLACE_PACK_SLACK_YD });
        }

        // The map: each member adds what threatens it, one entry for one effect.
        seen[i] = BotHazard::CollectShared(player, BotHazard::SEARCH_RANGE);
        for (BotHazard::Hazard const& hazard : seen[i])
        {
            if (!hazard.Source || BotSoakOrders::IsWholePartyCircle(player, hazard.SpellId) || BotSoakOrders::IsWholePartyCircle(player, hazard.TriggerSpellId))
                continue;
            // An effect the victim itself carries moves with the fight: no place beside it is out of it.
            if (hold.Has && hazard.Source == hold.Victim && !hazard.Frontal && !hazard.HasPoint && !BotHazard::IsCastArea(hazard))
                continue;
            uint8 const bit = uint8(1 << i);
            ObjectGuid const source = hazard.Source->GetGUID();
            auto known = std::find_if(plan.Dangers.begin(), plan.Dangers.end(), [&](BotPlacePlan::Danger const& danger)
                { return danger.Source == source && danger.Spot == hazard.Spot && danger.SpellId == hazard.SpellId && danger.Shape.Frontal == (hazard.Frontal || hazard.Moving); });
            if (known == plan.Dangers.end())
            {
                BotPlacePlan::Danger danger;
                danger.Shape = BotHazard::ShapeOf(player, hazard);
                danger.Shape.Radius -= player->GetCombatReach();
                if (danger.Shape.HalfWidth > 0.0f)
                    danger.Shape.HalfWidth -= player->GetCombatReach();
                danger.Shape.StrikesInSec = StrikesInSec(hazard, danger.Shape);
                danger.SpellId = hazard.SpellId;
                danger.Source = source;
                danger.Spot = hazard.Spot;
                danger.Threatens = 0;
                danger.Due = 0;
                known = plan.Dangers.insert(plan.Dangers.end(), danger);
            }
            known->Threatens |= bit;
            // A member that stands in no danger's own shape (`Inside`) has nothing to leave; one it leaves later casts on until then.
            if (hazard.Inside && !(member.Part != Role::Melee && BotHazard::ImpactNotDue(player, hazard)) && !BotShelterOrders::StaysUnder(player, hazard))
                known->Due |= bit;
        }
        if (BotEncounter::NoGo noGo; BotEncounter::ActiveNoGo(player, noGo))
        {
            BotPlacePlan::Danger danger;
            danger.Shape.X = noGo.X;
            danger.Shape.Y = noGo.Y;
            danger.Shape.Radius = noGo.Radius;
            danger.Threatens = uint8(1 << i);
            danger.Due = 0;
            plan.Dangers.push_back(danger);
        }
        plan.Members.push_back(std::move(member));
    }

    if (std::size_t const anchor = BotPlacePlan::MusterAnchor(plan); plan.MusterInSec >= 0.0f && anchor < players.size() && players[anchor]->isMoving())
    {
        plan.HasMusterPoint = true;
        std::tie(plan.MusterX, plan.MusterY) = WalkedTo(players[anchor], plan.MusterInSec);
    }

    // Out of the healer's reach: only in a fight that stands, for a member that stood there for PLACE_OUT_MS.
    if (healer)
        plan.HealYd = std::max(10.0f, sBotRotationMgr->HealRange(healer) - PLACE_HEAL_MARGIN_YD);
    bool const stands = healer && tank && tank != healer && tank->IsInCombat() && !tank->isMoving();
    for (std::size_t i = 0; i < players.size(); ++i)
    {
        BotPlacePlan::Member& member = plan.Members[i];
        auto const unreached = [&](Player* mate)
            { return mate != healer && mate->IsInCombat() && (mate->GetExactDist2d(healer) > plan.HealYd || !healer->IsWithinLOSInMap(mate)
                || BotPlacePlan::Clouded(plan, mate->GetPositionX(), mate->GetPositionY(), healer->GetPositionX(), healer->GetPositionY())); };
        bool const apart = healer && member.Part != Role::Healer && member.Part != Role::Tank && unreached(players[i]);
        // One that dies there goes at once, whether the tank stands or draws and whatever it waits for.
        member.Dying = apart && DiesUnreached(players[i], member.Part) && sBotMgr->IsBotLoggedIn(member.Guid) && !OwnedElsewhere(players[i], true);
        if (member.Dying)
            member.Ordered = true;
        bool const out = (stands || member.Dying) && member.Ordered && BotPlacePlan::CountsUnreached(member.Part, member.Part == Role::Healer && unreached(tank),
            apart, BotGateOrders::HoldsBot(players[i]), member.Dying);
        uint32& since = party.OutMs[member.Guid];
        if (!out)
            since = 0;
        else if (!since)
            since = now ? now : 1;
        member.OutOfReach = out && getMSTimeDiff(since, now) >= (member.Dying ? PLACE_DYING_OUT_MS : PLACE_OUT_MS);
    }

    // The clouds no cast goes in or out of: each area of a caster whose aura keeps a member from casting past its edge.
    for (Player const* const player : players)
        for (AuraEffect const* const effect : player->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ALL_TARGETING))
            if (Unit const* const caster = effect->GetCaster())
                for (AreaTrigger const* const area : caster->GetAreaTriggers([](AreaTrigger const* trigger) { return trigger->IsInWorld() && !trigger->IsRemoved(); }))
                    if (player->GetExactDist2d(area) <= area->GetMaxSearchRadius() + player->GetCombatReach()
                        && std::none_of(plan.Clouds.begin(), plan.Clouds.end(), [area](BotPlacePlan::Cloud const& cloud) { return cloud.X == area->GetPositionX() && cloud.Y == area->GetPositionY(); }))
                        plan.Clouds.push_back({ area->GetPositionX(), area->GetPositionY(), area->GetMaxSearchRadius() });

    plan.Sleepers = BotWayOrders::SleepersOf(asker ? asker : players.front());

    std::vector<float> floors(players.size(), 0.0f);
    std::deque<BotAIDetail::EscapeGround> grounds;
    for (Player* const player : players)
        grounds.emplace_back(player, BotAIDetail::ESCAPE_GROUND_YD);
    // Why each member's better places were refused: `x,y:reason` in the order they were asked.
    std::vector<std::string> refusals(players.size());
    std::vector<BotPlacePlan::Place> const places = BotPlacePlan::Assign(plan, config, [&](std::size_t index, float x, float y, float& pathYd)
    {
        Player* const player = players[index];
        auto const refuse = [&](char const* why)
        {
            refusals[index] += Trinity::StringFormat("{}{:.1f},{:.1f}:{}", refusals[index].empty() ? "" : " ", x, y, why);
            return false;
        };
        float z = 0.0f;
        // A place beside the anchor of a muster is not bound to the member's victim.
        std::size_t const anchor = plan.MusterInSec >= 0.0f ? BotPlacePlan::MusterAnchor(plan) : players.size();
        bool const musters = anchor < players.size() && (plan.HasMusterPoint ? std::hypot(plan.MusterX - x, plan.MusterY - y)
            : players[anchor]->GetExactDist2d(x, y)) <= config.MusterYd;
        // Nor is one that keeps a member alive.
        bool const free = musters || (plan.Members[index].Dying && plan.Members[index].OutOfReach);
        if (BotHazard::WalkMeetsWanderer(player, seen[index], x, y))
            return refuse("wanderer");
        BotAIDetail::SpotRejects rejects;
        if (!BotAIDetail::EscapeSpotUsable(player, free ? BotAIDetail::VictimHold() : holds[index], x, y, z, &rejects, &pathYd))
            return refuse(rejects.Move ? "unpulled" : rejects.Path ? "path" : rejects.Long ? "long" : rejects.Strike ? "strike" : rejects.Floor ? "floor"
                : rejects.Liquid ? "liquid" : "sight");
        Player const* const partner = player == healer ? tank : healer;
        if (partner && partner != player && !partner->IsWithinLOS(x, y, z + PLACE_EYE_YD))
            return refuse("partner_sight");
        if (BotWayOrders::WalkMeets(player, x, y, z))
            return refuse("way_meets");
        floors[index] = z;
        return true;
    }, [&grounds](std::size_t index, float x, float y) { return grounds[index].CutOff(x, y); },
        [&players](std::size_t index, BotHazard::EscapeQuery& query) { BotHazard::NoteTicks(players[index], query); });
    party.Dangers = std::move(plan.Dangers);

    for (BotPlacePlan::Place const& place : places)
    {
        Player* const player = players[place.Member];
        if (Order* const old = OpenOf(board, player->GetGUID()))
            Close(board, *old, OrderState::Cancelled, Reason::OtherOrder, now);
        Order order;
        order.Kind = OrderKind::Place;
        order.Bot = player->GetGUID();
        order.BotName = player->GetName();
        order.Party = groupGuid;
        BotOrder::PositionFields& position = order.Position;
        position.Role = PositionRoleOf(plan.Members[place.Member].Part);
        position.Need = BotPlacePlan::NeedName(place.Why);
        position.X = place.X;
        position.Y = place.Y;
        position.Z = floors[place.Member];
        position.ToleranceYd = PLACE_TOLERANCE_YD;
        position.TravelYd = place.WalkYd;
        position.Late = place.Late;
        position.Dying = plan.Members[place.Member].Dying;
        position.DeadlineMs = now + (place.Why == Need::Muster ? uint32(std::max(musterMs >= 0 ? musterMs : thrown.InMs, 0))
            : place.Why == Need::Near ? uint32(plan.Coming.BeginSec * 1000.0f) : place.DueSec >= 0.0f ? uint32(place.DueSec * 1000.0f)
            : uint32(place.WalkYd / std::max(1.0f, plan.Members[place.Member].Speed) * 1000.0f) + PLACE_SLACK_MS);
        float nearest = -1.0f;
        for (Player const* const mate : players)
            if (mate != player)
                if (float const yd = mate->GetExactDist2d(place.X, place.Y); nearest < 0.0f || yd < nearest)
                    nearest = yd;
        position.ClearYd = nearest;
        // A long way out of a danger, and what kept the member from the nearer places.
        constexpr float PLACE_LONG_YD = 6.0f;
        if (place.Why == Need::Hazard && place.WalkYd > PLACE_LONG_YD)
            BotEvent("Group", "controller", "place_far").Bot(player).Real("walk_yd", place.WalkYd).Real("cost", place.Cost).Real("spot_x", place.X)
                .Real("spot_y", place.Y).Str("refused", refusals[place.Member]).Emit();
        board.Issue(std::move(order), now);
        // Its reach is judged again PLACE_OUT_MS from now: the healer moves too, and a walk is not turned every plan.
        if (place.Why == Need::Reach)
            party.OutMs[player->GetGUID()] = now ? now : 1;
    }
    if (asker && !OpenOf(board, asker->GetGUID()))
        party.NoPlaceMs[asker->GetGUID()] = now ? now : 1;
}

void BotPlaceOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller.OrderBoard();
    State& state = controller.PlaceState();
    std::erase_if(state.Parties, [&controller](std::pair<ObjectGuid const, Party> const& entry) { return !controller.FindRun(entry.first); });

    for (Order& order : board.Of(OrderKind::Place))
    {
        if (!BotOrder::IsOpen(order.State))
            continue;
        Player* const member = ObjectAccessor::GetPlayer(map, order.Bot);
        std::string const need = order.Position.Need;
        bool const there = member && member->GetExactDist2d(order.Position.X, order.Position.Y) <= order.Position.ToleranceYd;
        uint32 const age = getMSTimeDiff(order.IssuedMs, now);
        if (!member || !member->IsAlive())
            Close(board, order, OrderState::Cancelled, Reason::Dead, now);
        else if (!member->IsInCombat())
            Close(board, order, OrderState::Cancelled, Reason::NeedGone, now);
        else if (order.State == OrderState::Issued)
        {
            if (age > PLACE_UNASKED_MS)
                Close(board, order, OrderState::Cancelled, Reason::NeedGone, now);
        }
        else if (need == BotPlacePlan::NeedName(Need::Muster))
        {
            // It holds until the cast has landed: that cast's next one is far off then.
            if (!GathersFor(member))
                Close(board, order, there ? OrderState::Landed : OrderState::Missed, there ? Reason::None : Reason::Range, now);
            else if (there && order.State != OrderState::Fired)
                Close(board, order, OrderState::Fired, Reason::None, now);
        }
        else if (need == BotPlacePlan::NeedName(Need::Near))
        {
            // It holds until the cast begins; from then on the member leaves the arc like any other danger.
            bool const near = there || order.State == OrderState::Fired;
            if (BotPlacePlan::Arc const arc = ArcOf(member); arc.BeginSec < 0.0f)
                Close(board, order, near ? OrderState::Landed : OrderState::Missed, near ? Reason::None : Reason::Range, now);
            else if (order.State != OrderState::Fired && MissingYd(member, arc) <= 0.0f)
                Close(board, order, OrderState::Fired, Reason::None, now);
        }
        else if (need == "carried")
        {
            if (BotHazard::CarriedArea carried; !CarriesCircle(member, carried))
                Close(board, order, OrderState::Landed, Reason::None, now);
        }
        else if (order.State == OrderState::Fired)
        {
            // A member that stepped out of another's circle stays out until that circle is gone, one that would have died in the healer's reach until it is well.
            bool circle = false;
            if (need == "apart")
                if (Group const* const group = member->GetGroup())
                    for (GroupReference const& reference : group->GetMembers())
                        if (Player* const mate = reference.GetSource(); mate && mate != member && mate->IsAlive() && mate->IsInMap(member))
                            if (BotHazard::CarriedArea carried; CarriesCircle(mate, carried))
                                circle = true;
            if (CallsDying(order) && age <= PLACE_KEEP_MS && StaysForHeal(member))
                circle = true;
            if (!circle)
                Close(board, order, OrderState::Landed, Reason::None, now);
        }
        else if (there)
            Close(board, order, OrderState::Fired, Reason::None, now);
        else if (need == "reach" ? age > PLACE_REACH_BOUND_MS : BotOrder::Diff(now, order.Position.DeadlineMs) > int64(PLACE_SLACK_MS))
            Close(board, order, OrderState::Missed, Reason::Range, now);
    }

    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        auto const* const run = controller.FindRun(groupGuid);
        if (!run || run->MapId != map->GetId() || run->Ending)
            continue;
        Player* member = nullptr;
        if (Group const* const group = sGroupMgr->GetGroupByGUID(groupGuid))
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const player = reference.GetSource(); player && player->IsInWorld() && player->GetMap() == map && player->IsAlive() && player->IsInCombat())
                {
                    member = player;
                    break;
                }
        if (member)
            PlanParty(controller, groupGuid, state.Parties[groupGuid], nullptr, Need::None, now);
    }
    BotOrder::EmitChanges(board, map);
    board.EraseIf([now](Order const& order)
        { return order.Kind == OrderKind::Place && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(PLACE_KEEP_MS); });
}

namespace
{
    /// Takes \a order up: accepted, its place as the answer.
    void TakeUp(BotOrder::Board& board, Order& order, Player* bot, uint32 now, BotPlaceOrders::Answer& answer)
    {
        if (order.State == OrderState::Issued)
            board.Ack(order.Id, Reason::None, now);
        answer.Order = order.Id;
        answer.X = order.Position.X;
        answer.Y = order.Position.Y;
        answer.Z = order.Position.Z;
        answer.PathYd = std::max(order.Position.TravelYd, bot->GetExactDist2d(order.Position.X, order.Position.Y));
        answer.Late = order.Position.Late;
        answer.Stays = CallsDying(order);
        std::string const need = order.Position.Need;
        for (Need const one : { Need::Hazard, Need::Carried, Need::Apart, Need::Muster, Need::Near, Need::Reach })
            if (need == BotPlacePlan::NeedName(one))
                answer.Need = one;
    }
}

BotPlaceOrders::Answer BotPlaceOrders::Ask(Player* bot, BotHazard::EscapeQuery const& query, Need need)
{
    Answer answer;
    Group const* const group = bot->GetGroup();
    if (!group || group->isRaidGroup() || !bot->GetMap()->IsDungeon())
    {
        answer.Why = "no_party";
        return answer;
    }
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller || !controller->FindRun(group->GetGUID()))
    {
        answer.Why = "no_run";
        return answer;
    }
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller->OrderBoard();
    Party& party = controller->PlaceState().Parties[group->GetGUID()];
    // The place the member has is good as long as nothing hurts there, its way from here meets no strike and it has not gone off since it was
    // given it, and for the bearer of a circle no member stands in it.
    auto const good = [&](Order const& order)
    {
        if (!StillGood(query, order.Position.X, order.Position.Y)
            || BotPlacePlan::Strayed(order.Position.TravelYd, bot->GetExactDist2d(order.Position.X, order.Position.Y))
            || BotHazard::StepMeetsStrike(bot, order.Position.X, order.Position.Y))
            return false;
        BotHazard::CarriedArea carried;
        if (need != Need::Carried || !CarriesCircle(bot, carried))
            return true;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const mate = reference.GetSource(); mate && mate != bot && mate->IsAlive() && mate->IsInMap(bot)
                && mate->GetExactDist2d(order.Position.X, order.Position.Y) <= carried.Radius + mate->GetCombatReach())
                return false;
        return true;
    };

    Order* order = OpenOf(board, bot->GetGUID());
    if (!order || !good(*order))
    {
        uint32 const lastNone = party.NoPlaceMs[bot->GetGUID()];
        if (lastNone && getMSTimeDiff(lastNone, now) < PLACE_NONE_MS)
        {
            answer.Why = "no_place";
            return answer;
        }
        if (order)
            Close(board, *order, OrderState::Cancelled, Reason::Hazard, now);
        PlanParty(*controller, group->GetGUID(), party, bot, need, now);
        order = OpenOf(board, bot->GetGUID());
        if (order && !StillGood(query, order->Position.X, order->Position.Y))
        {
            // The member's own view holds a danger the plan does not.
            Close(board, *order, OrderState::Refused, Reason::Hazard, now);
            party.RefusedPlaces.push_back({ bot->GetGUID(), order->Position.X, order->Position.Y, now });
            order = nullptr;
            answer.Why = "refused";
        }
        else if (!order)
            answer.Why = "no_place";
    }
    if (order)
        TakeUp(board, *order, bot, now, answer);
    BotOrder::EmitChanges(board, bot->GetMap());
    return answer;
}

BotPlaceOrders::Answer BotPlaceOrders::Standing(Player* bot, BotHazard::EscapeQuery const& query)
{
    Answer answer;
    if (!bot->GetGroup() || bot->GetGroup()->isRaidGroup() || !bot->GetMap()->IsDungeon())
        return answer;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return answer;
    BotOrder::Board& board = controller->OrderBoard();
    Order* const order = OpenOf(board, bot->GetGUID());
    if (!order)
        return answer;
    std::string const need = order->Position.Need;
    bool const musters = need == BotPlacePlan::NeedName(Need::Muster);
    bool const nears = need == BotPlacePlan::NeedName(Need::Near);
    if (need != BotPlacePlan::NeedName(Need::Apart) && need != BotPlacePlan::NeedName(Need::Reach) && !musters && !nears)
        return answer;
    uint32 const now = getMSTime();
    // The cast has landed: the order holds the member no longer, least of all in the throw.
    if (musters && !GathersFor(bot))
    {
        bool const there = bot->GetExactDist2d(order->Position.X, order->Position.Y) <= order->Position.ToleranceYd || order->State == OrderState::Fired;
        Close(board, *order, there ? OrderState::Landed : OrderState::Missed, there ? Reason::None : Reason::Range, now);
        BotOrder::EmitChanges(board, bot->GetMap());
        return answer;
    }
    // Near enough to leave the arc, or the cast has begun: the order moves the member no longer.
    if (nears)
    {
        BotPlacePlan::Arc const arc = ArcOf(bot);
        float const missingYd = arc.BeginSec >= 0.0f ? MissingYd(bot, arc) : 0.0f;
        if (missingYd <= 0.0f)
            return answer;
        answer.SpareMs = int32((arc.BeginSec - missingYd / std::max(bot->GetSpeed(MOVE_RUN), 1.0f)) * 1000.0f);
    }
    if (OwnedElsewhere(bot, musters || CallsDying(*order)) || !StillGood(query, order->Position.X, order->Position.Y)
        || BotHazard::StepMeetsStrike(bot, order->Position.X, order->Position.Y))
        Close(board, *order, OrderState::Cancelled, Reason::Hazard, now);
    else
        TakeUp(board, *order, bot, now, answer);
    BotOrder::EmitChanges(board, bot->GetMap());
    return answer;
}

void BotPlaceOrders::Arrived(Player* bot, uint64 id)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return;
    BotOrder::Board& board = controller->OrderBoard();
    if (Order* const order = board.Find(id); order && order->State == OrderState::Accepted)
    {
        Close(board, *order, OrderState::Fired, Reason::None, getMSTime());
        BotOrder::EmitChanges(board, bot->GetMap());
    }
}

void BotPlaceOrders::Left(Player* bot)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return;
    BotOrder::Board& board = controller->OrderBoard();
    if (Order* const order = OpenOf(board, bot->GetGUID()); order && order->State != OrderState::Issued
        && std::string(order->Position.Need) == BotPlacePlan::NeedName(Need::Hazard))
    {
        Close(board, *order, OrderState::Landed, Reason::None, getMSTime());
        BotOrder::EmitChanges(board, bot->GetMap());
    }
}

void BotPlaceOrders::Refuse(Player* bot, float x, float y)
{
    Group const* const group = bot->GetGroup();
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!group || !controller)
        return;
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller->OrderBoard();
    if (Order* const order = OpenOf(board, bot->GetGUID()); order && std::hypot(order->Position.X - x, order->Position.Y - y) < PLACE_TOLERANCE_YD)
    {
        Close(board, *order, OrderState::Refused, Reason::Range, now);
        BotOrder::EmitChanges(board, bot->GetMap());
    }
    controller->PlaceState().Parties[group->GetGUID()].RefusedPlaces.push_back({ bot->GetGUID(), x, y, now });
}
