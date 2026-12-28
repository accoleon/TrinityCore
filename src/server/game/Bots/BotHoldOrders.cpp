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

#include "BotHoldOrders.h"
#include "BotAI.h"
#include "BotBoonOrders.h"
#include "BotCrossOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotEncounter.h"
#include "BotGroupEvent.h"
#include "BotIds.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotPrepOrders.h"
#include "BotRotationMgr.h"
#include "BotSteer.h"
#include "Creature.h"
#include "Group.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include <algorithm>
#include <cmath>

using namespace BotDungeonDetail;

namespace
{
    using BotHoldRules::Candidate;
    using BotHoldRules::Miss;
    using BotHoldRules::Stand;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    /// The long crowd controls a member holds a creature with. Creature types, range, cast time, cooldown, duration, form and
    /// the need for a peaceful target are the spell data's.
    struct HoldAbility
    {
        uint8 Class;
        uint32 Spell;
    };
    constexpr HoldAbility HOLD_ABILITIES[] =
    {
        { CLASS_ROGUE, 6770 },          // Sap
        { CLASS_DEMON_HUNTER, 217832 }, // Imprison
        { CLASS_MONK, 115078 },         // Paralysis
        { CLASS_MAGE, 118 },            // Polymorph
        { CLASS_SHAMAN, 51514 },        // Hex
        { CLASS_DRUID, 2637 },          // Hibernate
        { CLASS_PALADIN, 20066 },       // Repentance
        { CLASS_PRIEST, 9484 },         // Shackle Undead
        { CLASS_WARLOCK, 710 },         // Banish
        { CLASS_ROGUE, 2094 },          // Blind
    };

    constexpr uint32 SPELL_STEALTH = 1784;
    constexpr uint32 HOLD_TRY_MS = 200;
    constexpr uint32 HOLD_CLAIM_MS = 1000;
    // The cast's hit and its aura land within this of its end.
    constexpr uint32 HOLD_LAND_MS = 1000;
    // A closed record names a failed ability for this long; one whose control stands is kept while it does.
    constexpr uint32 HOLD_KEEP_MS = 20000;
    // The control is cast this far inside its range: the creature may move meanwhile.
    constexpr float HOLD_RANGE_MARGIN_YD = 1.0f;
    constexpr float HOLD_AT_SPOT_YD = 2.0f;
    constexpr uint32 HOLD_MAX_REFUSALS = 5;

    bool NeedsStealth(SpellInfo const* info)
    {
        return (info->Stances & (UI64LIT(1) << (FORM_STEALTH - 1))) != 0;
    }

    bool NeedsPeace(SpellInfo const* info)
    {
        return NeedsStealth(info) || info->HasAttribute(SPELL_ATTR1_ONLY_PEACEFUL_TARGETS);
    }

    bool Lost(Player const* member)
    {
        return member->HasUnitState(UNIT_STATE_LOST_CONTROL);
    }

    /// Whether an ability that damage ends would end at the next tick of a damage effect on \a target.
    bool BurnsNow(Creature const* target)
    {
        return target->HasAuraType(SPELL_AURA_PERIODIC_DAMAGE) || target->HasAuraType(SPELL_AURA_PERIODIC_LEECH)
            || target->HasAuraType(SPELL_AURA_PERIODIC_DAMAGE_PERCENT);
    }

    /// Whether \a info makes its target immune to all damage while it holds it (Banish).
    bool ShieldsTarget(SpellInfo const* info)
    {
        return std::any_of(info->GetEffects().begin(), info->GetEffects().end(), [](SpellEffectInfo const& effect)
            { return effect.IsAura(SPELL_AURA_SCHOOL_IMMUNITY) && (effect.MiscValue & SPELL_SCHOOL_MASK_ALL) == SPELL_SCHOOL_MASK_ALL; });
    }

    Candidate CandidateOf(ObjectGuid tank, Player* member, Creature const* target, SpellInfo const* info)
    {
        Candidate of;
        of.RealPlayer = BotIds::IsRealPlayer(member) || !BotRunRef::OfBot(member->GetGUID()).Member();
        of.Alive = member->IsAlive();
        // A flight by an ability of its own ends within a moment, long before the hold is cast.
        of.Controlled = member->HasUnitState(UNIT_STATE_CONTROLLED | UNIT_STATE_POSSESSED) || BotCrossOrders::IsCrossing(member) || member->GetVehicle();
        of.Puller = member->GetGUID() == tank;
        of.Healer = sBotRotationMgr->IsPartyHealer(member);
        of.MemberFights = member->IsInCombat();
        of.CalmMember = NeedsStealth(info) || info->HasAttribute(SPELL_ATTR0_NOT_IN_COMBAT_ONLY_PEACEFUL);
        of.CalmTarget = NeedsPeace(info);
        of.TypeFits = info->CheckTargetCreatureType(target);
        of.Immune = target->IsImmunedToSpell(info, MAX_EFFECT_MASK, member);
        of.Shields = ShieldsTarget(info);
        of.CanHide = !NeedsStealth(info) || member->HasStealthAura() || member->HasSpell(SPELL_STEALTH);
        of.ReadyMs = uint32(std::max<int64>(0, duration_cast<Milliseconds>(member->GetSpellHistory()->GetRemainingCooldown(info)).count()));
        of.CastMs = info->CalcCastTime();
        uint32 level = 0;
        if (info->GetDiminishingReturnsGroupType() == DRTYPE_ALL)
            if (DiminishingGroup const group = info->GetDiminishingReturnsGroupForSpell())
                level = uint32(target->GetDiminishing(group));
        of.HoldMs = BotHoldRules::DiminishedMs(uint32(std::max(0, info->GetMaxDuration())), level);
        of.Yd = member->GetDistance(target);
        of.RangeYd = std::max(0.0f, info->GetMaxRange(false, member) - HOLD_RANGE_MARGIN_YD);
        of.YardsPerSec = member->GetSpeed(MOVE_RUN);
        return of;
    }

    /// The time left on the ability's aura on \a target, by any caster (0: none).
    uint32 HoldLeftMs(Creature const* target, uint32 spell)
    {
        Aura const* const aura = target->GetAura(spell);
        return !aura ? 0 : aura->GetDuration() < 0 ? 600000 : uint32(aura->GetDuration());
    }

    Order const* NewestFor(BotOrder::Board const& board, ObjectGuid party, ObjectGuid target)
    {
        Order const* newest = nullptr;
        for (Order const& order : board.Of(OrderKind::Hold))
            if (order.Party == party && order.Target == target && (!newest || order.Id > newest->Id))
                newest = &order;
        return newest;
    }
}

std::optional<BotHoldOrders::Choice> BotHoldOrders::Choose(BotInstanceController& controller, Run const& run, Creature* target,
    uint32 needMs, uint32 boundMs, std::set<ObjectGuid> const& without, uint32 now, bool amidDamage)
{
    Player* const puller = ObjectAccessor::GetPlayer(target->GetMap(), run.Tank);
    Group* const group = puller ? puller->GetGroup() : nullptr;
    if (!group || !target->IsAlive())
        return std::nullopt;

    std::set<uint32> failed;
    for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Hold))
        if (order.Party == run.Group && order.Target == target->GetGUID() && (order.State == OrderState::Missed || order.State == OrderState::Refused
            || order.State == OrderState::Expired))
            failed.insert(order.Spell);

    BotHoldRules::Purpose const purpose{ needMs, boundMs, amidDamage };
    BotHoldRules::Quarry const quarry{ target->IsInCombat(), BurnsNow(target) };
    std::vector<Candidate> candidates;
    std::vector<std::pair<Player*, uint32>> of;
    std::string reasons;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMap() != target->GetMap() || without.count(member->GetGUID()))
            continue;
        for (HoldAbility const& ability : HOLD_ABILITIES)
        {
            SpellInfo const* const info = ability.Class == member->GetClass() && member->HasSpell(ability.Spell) && !failed.count(ability.Spell)
                ? sSpellMgr->GetSpellInfo(ability.Spell, DIFFICULTY_NONE) : nullptr;
            if (!info)
                continue;
            candidates.push_back(CandidateOf(run.Tank, member, target, info));
            of.emplace_back(member, ability.Spell);
            reasons += Trinity::StringFormat("{}{}:{}={}", reasons.empty() ? "" : " ", member->GetName(), ability.Spell,
                BotHoldRules::MissName(BotHoldRules::MissOf(candidates.back(), quarry, purpose)));
        }
    }
    std::size_t const pick = BotHoldRules::Pick(candidates, quarry, purpose);
    std::optional<Choice> choice;
    if (pick < candidates.size())
        choice = Choice{ of[pick].first->GetGUID(), of[pick].second, BotHoldRules::LandsMs(candidates[pick]), candidates[pick].HoldMs };

    std::string const answer = Trinity::StringFormat("{}:{}|{}", choice ? choice->Member.GetCounter() : 0, choice ? choice->Spell : 0, reasons);
    std::string& last = controller.HoldState().Choices[target->GetGUID()];
    if (last != answer)
    {
        last = answer;
        RunRow("hold", "choice", choice ? of[pick].first : puller, run.Group, run.InstanceId).UInt("target_entry", target->GetEntry())
            .UInt("spawn", target->GetSpawnId()).UInt("spell", choice ? choice->Spell : 0).UInt("need_ms", needMs).UInt("bound_ms", boundMs)
            .UInt("lands_ms", choice ? choice->LandsMs : 0).UInt("hold_ms", choice ? choice->HoldMs : 0).Bool("target_fights", quarry.Fights)
            .Str("candidates", reasons).UInt("at_ms", now).Emit();
    }
    return choice;
}

uint64 BotHoldOrders::Issue(BotInstanceController& controller, Run const& run, Choice const& choice, Creature* target, uint32 needMs,
    uint32 boundMs, float x, float y, float z, char const* asker, uint32 now)
{
    BotOrder::Board& board = controller.OrderBoard();
    Player const* const member = ObjectAccessor::GetPlayer(target->GetMap(), choice.Member);
    if (!member)
        return 0;
    Cancel(controller, run, target->GetGUID(), Reason::OtherOrder, now);
    Order order;
    order.Kind = OrderKind::Hold;
    order.Bot = choice.Member;
    order.BotName = member->GetName();
    order.Party = run.Group;
    order.Target = target->GetGUID();
    order.TargetEntry = target->GetEntry();
    order.Spell = choice.Spell;
    order.Hold.Asker = asker;
    order.Hold.NeedMs = needMs;
    order.Hold.BoundMs = boundMs;
    order.Hold.X = x;
    order.Hold.Y = y;
    order.Hold.Z = z;
    Order& issued = board.Issue(std::move(order), now);
    uint64 const id = issued.Id;
    board.SetState(issued, OrderState::Accepted, Reason::None, now);
    return id;
}

BotHoldRules::Stand BotHoldOrders::StandOf(BotInstanceController& controller, Run const& run, Creature const* target, uint32 needMs)
{
    Order const* const order = NewestFor(std::as_const(controller.OrderBoard()), run.Group, target->GetGUID());
    if (!order)
        return Stand::Over;
    uint32 const leftMs = HoldLeftMs(target, order->Spell);
    return BotHoldRules::StandOf(BotOrder::IsOpen(order->State), leftMs != 0, leftMs, needMs);
}

void BotHoldOrders::Cancel(BotInstanceController& controller, Run const& run, ObjectGuid target, Reason why, uint32 now)
{
    BotOrder::Board& board = controller.OrderBoard();
    for (Order& order : board.Of(OrderKind::Hold))
        if (order.Party == run.Group && order.Target == target && BotOrder::IsUnfired(order.State))
            board.SetState(order, OrderState::Cancelled, why, now);
}

void BotHoldOrders::Plan(BotInstanceController& controller, Map* map)
{
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller.OrderBoard();
    for (Order& order : board.Of(OrderKind::Hold))
    {
        Creature const* const target = map->GetCreature(order.Target);
        uint32 const leftMs = target && target->IsAlive() ? HoldLeftMs(target, order.Spell) : 0;
        if (!BotOrder::IsOpen(order.State))
        {
            // The control ended: before its time by damage, or by itself.
            if (order.State == OrderState::Landed && order.Hold.UntilMs && !leftMs)
            {
                int64 const early = BotOrder::Diff(order.Hold.UntilMs, now);
                BotEvent("Group", "hold", "ended").By("framework").UInt("order_id", order.Id).Str("bot", order.BotName)
                    .UInt("party", order.Party.GetCounter()).UInt("target_entry", order.TargetEntry).UInt("spell", order.Spell)
                    .Int("early_ms", std::max<int64>(0, early)).Bool("target_alive", target && target->IsAlive())
                    .Bool("target_fights", target && target->IsInCombat()).UInt("instance_id", map->GetInstanceId()).Emit();
                order.Hold.UntilMs = 0;
            }
            continue;
        }
        Player const* const member = ObjectAccessor::GetPlayer(map, order.Bot);
        if (!controller.FindRun(order.Party))
            board.SetState(order, OrderState::Cancelled, Reason::WindowClosed, now);
        else if (!target || !target->IsAlive())
            board.SetState(order, OrderState::Cancelled, Reason::TargetDead, now);
        else if (leftMs)
        {
            order.Hold.UntilMs = now + leftMs;
            board.SetState(order, OrderState::Landed, Reason::None, now);
        }
        else if (!member || !member->IsAlive())
            board.SetState(order, OrderState::Cancelled, Reason::Dead, now);
        else if (order.State == OrderState::Fired)
        {
            if (!member->HasUnitState(UNIT_STATE_CASTING) && getMSTimeDiff(order.StateMs, now) >= HOLD_LAND_MS)
                board.SetState(order, OrderState::Missed, Reason::NoOutcome, now);
        }
        else if (Lost(member))
            board.SetState(order, OrderState::Cancelled, Reason::Stunned, now);
        else if (getMSTimeDiff(order.IssuedMs, now) > order.Hold.BoundMs)
            board.SetState(order, OrderState::Expired, Reason::Deadline, now);
    }
    board.EraseIf([now](Order const& order)
    {
        return order.Kind == OrderKind::Hold && !BotOrder::IsOpen(order.State) && !order.Hold.UntilMs
            && BotOrder::Diff(now, order.StateMs) > int64(HOLD_KEEP_MS);
    });
    std::erase_if(controller.HoldState().Choices, [map](auto const& choice)
    {
        Creature const* const target = map->GetCreature(choice.first);
        return !target || !target->IsAlive();
    });
    PlanAdds(controller, map, now);
    BotOrder::EmitChanges(board, map);
}

void BotHoldOrders::PlanAdds(BotInstanceController& controller, Map* map, uint32 now)
{
    // The add is held while the party kills the other one, and until both cannot cast at once.
    constexpr uint32 ADD_NEED_MS = 10000;
    constexpr uint32 ADD_BOUND_MS = 5000;
    constexpr float ADD_SEARCH_YD = 45.0f;
    std::set<ObjectGuid>& heldAdds = controller.HoldState().HeldAdds;
    std::erase_if(heldAdds, [map](ObjectGuid guid)
    {
        Creature const* const add = map->GetCreature(guid);
        return !add || !add->IsAlive();
    });
    for (ObjectGuid const& party : controller.RunGroups())
    {
        Run const* const run = controller.FindRun(party);
        Player* const tank = run ? ObjectAccessor::GetPlayer(map, run->Tank) : nullptr;
        Creature* boss = nullptr;
        BotEncounter::Policy const* const policy = tank && tank->IsInCombat() ? BotEncounter::ActivePolicy(tank, &boss) : nullptr;
        if (!policy || !boss || policy->PriorityAdds.empty())
            continue;
        std::vector<Creature*> creatures;
        std::vector<BotHoldRules::Add> adds;
        for (uint32 const entry : policy->PriorityAdds)
        {
            std::vector<Creature*> found;
            boss->GetCreatureListWithEntryInGrid(found, entry, ADD_SEARCH_YD);
            for (Creature* const add : found)
            {
                if (!add->IsAlive() || !add->IsInCombat())
                    continue;
                Order const* const order = NewestFor(std::as_const(controller.OrderBoard()), party, add->GetGUID());
                if (order && order->State == OrderState::Landed)
                    heldAdds.insert(add->GetGUID());
                creatures.push_back(add);
                adds.push_back({ add->GetPositionX(), add->GetPositionY(), boss->GetExactDist2d(add), add->GetHealthPct(), !add->isMoving(),
                    heldAdds.contains(add->GetGUID()) || (order && BotOrder::IsOpen(order->State)) });
            }
        }
        std::size_t const pick = BotHoldRules::AddToHold(adds);
        if (pick == adds.size())
            continue;
        Creature* const add = creatures[pick];
        if (std::optional<Choice> const choice = Choose(controller, *run, add, ADD_NEED_MS, ADD_BOUND_MS, {}, now, true))
            Issue(controller, *run, *choice, add, ADD_NEED_MS, ADD_BOUND_MS, add->GetPositionX(), add->GetPositionY(), add->GetPositionZ(),
                "boss_add", now);
    }
}

bool BotHoldOrders::HoldsBot(Player const* bot)
{
    if (!bot || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    for (Order const& order : std::as_const(controller->OrderBoard()).Of(OrderKind::Hold))
        if (order.Bot == bot->GetGUID() && (BotOrder::IsUnfired(order.State) || (order.State == OrderState::Fired && bot->HasUnitState(UNIT_STATE_CASTING))))
            return true;
    return false;
}

bool BotHoldOrders::IsOrderedHeld(BotInstanceController& controller, Creature const* creature)
{
    for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Hold))
        if (order.Target == creature->GetGUID() && BotOrder::IsOpen(order.State))
            return true;
    return false;
}

bool BotHoldOrders::Spares(BotInstanceController& controller, Creature const* creature, float x, float y, float z, float radius, float margin)
{
    if (creature->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL))
        return true;
    for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Hold))
        if (order.Target == creature->GetGUID() && creature->HasAura(order.Spell))
            return BotHoldRules::AreaSpares(creature->GetExactDist(x, y, z), radius, creature->GetCombatReach(), margin);
    return true;
}

bool BotHoldOrders::Execute(BotInstanceController& controller, Player* bot, Run const& run, uint32 now, bool movementOverridden)
{
    BotOrder::Board& board = controller.OrderBoard();
    uint64 id = 0;
    for (Order const& view : std::as_const(board).Of(OrderKind::Hold))
        if (view.Bot == bot->GetGUID() && view.Party == run.Group && BotOrder::IsOpen(view.State))
            id = view.Id;
    Order* const order = id ? board.Find(id) : nullptr;
    if (!order)
        return false;

    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    // The cast breaks on movement; an instant one is over by now.
    if (order->State == OrderState::Fired)
    {
        if (!bot->HasUnitState(UNIT_STATE_CASTING) || movementOverridden)
            return false;
        if (ai)
            ai->ClaimMove(MoveOwner::Run, "hold_cast", getMSTime() + HOLD_CLAIM_MS);
        return true;
    }

    Creature* const target = ObjectAccessor::GetCreature(*bot, order->Target);
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(order->Spell, DIFFICULTY_NONE);
    if (!target || !info || !target->IsAlive())
    {
        board.SetState(*order, OrderState::Cancelled, Reason::TargetGone, now);
        return false;
    }
    // Somebody else's control stands already.
    if (target->HasAura(order->Spell))
        return false;
    // What the member or the creature has become since the choice.
    if ((NeedsStealth(info) && bot->IsInCombat()) || (NeedsPeace(info) && target->IsInCombat()))
    {
        board.SetState(*order, OrderState::Refused, Reason::Busy, now);
        return false;
    }
    if (movementOverridden || Lost(bot))
        return true;
    if (ai)
        ai->ClaimMove(MoveOwner::Run, "hold_walk", getMSTime() + HOLD_CLAIM_MS);
    if (order->Hold.TryMs && getMSTimeDiff(order->Hold.TryMs, now) < HOLD_TRY_MS)
        return true;
    order->Hold.TryMs = now ? now : 1;

    if (bot->IsMounted())
        bot->Dismount();
    if (NeedsStealth(info) && !bot->HasStealthAura())
        if (SpellInfo const* const stealth = sSpellMgr->GetSpellInfo(SPELL_STEALTH, DIFFICULTY_NONE))
            if (bot->GetSpellHistory()->IsReady(stealth) && !bot->GetSpellHistory()->HasGlobalCooldown(stealth))
                bot->CastSpell(bot, SPELL_STEALTH);

    float const rangeYd = std::max(0.0f, info->GetMaxRange(false, bot) - HOLD_RANGE_MARGIN_YD);
    if (bot->GetDistance(target) > rangeYd || !bot->IsWithinLOSInMap(target))
    {
        // The creature may still be on its way to the place the party works at, in the air: the member waits for it there.
        if (bot->GetExactDist2d(order->Hold.X, order->Hold.Y) > HOLD_AT_SPOT_YD)
            BotSteer::MoveTo(bot, order->Hold.X, order->Hold.Y, order->Hold.Z, "hold_walk");
        return true;
    }
    if (!bot->GetSpellHistory()->IsReady(info) || bot->GetSpellHistory()->HasGlobalCooldown(info) || (NeedsStealth(info) && !bot->HasStealthAura()))
        return true;
    if (info->CheckShapeshift(bot->GetShapeshiftForm()) != SPELL_CAST_OK && !NeedsStealth(info))
        bot->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
    if (info->CalcCastTime() && bot->isMoving())
    {
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
    }
    BotAI::FaceForAction(bot, target);
    SpellCastResult const result = bot->CastSpell(target, info->Id);
    // The cast's scripts may add orders: the record is looked up again after it.
    Order* const after = board.Find(id);
    if (!after)
        return true;
    if (result == SPELL_CAST_OK)
        board.SetState(*after, OrderState::Fired, Reason::None, now);
    else if (++after->Hold.Refusals == 1 || after->Hold.Refusals >= HOLD_MAX_REFUSALS)
    {
        RunRow("hold", "cast_refused", bot, run.Group, run.InstanceId).UInt("order_id", id).UInt("spell", info->Id).UInt("result", uint32(result))
            .UInt("target_entry", target->GetEntry()).Real("yd", bot->GetDistance(target)).UInt("refusals", after->Hold.Refusals).Emit();
        if (after->Hold.Refusals >= HOLD_MAX_REFUSALS)
            board.SetState(*after, OrderState::Refused, Reason::Unknown, now);
    }
    BotOrder::EmitChanges(board, bot->GetMap());
    return true;
}
