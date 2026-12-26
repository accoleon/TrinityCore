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

#include "BotOrderBoard.h"

namespace BotOrder
{
    char const* KindName(OrderKind kind)
    {
        switch (kind)
        {
            case OrderKind::Kick:          return "kick";
            case OrderKind::Tactic:        return "tactic";
            case OrderKind::GroupCooldown: return "group_cooldown";
            case OrderKind::External:      return "external";
            case OrderKind::Dispel:        return "dispel";
            case OrderKind::Soak:          return "soak";
            case OrderKind::WalkOut:       return "walk_out";
            case OrderKind::Stand:         return "stand";
            case OrderKind::Spread:        return "spread";
            case OrderKind::Stack:         return "stack";
            case OrderKind::Target:        return "target";
            case OrderKind::Tank:          return "tank";
            case OrderKind::BattleRes:     return "battle_res";
            case OrderKind::Defensive:     return "defensive";
            case OrderKind::Lust:          return "lust";
            case OrderKind::Keystone:      return "keystone";
            case OrderKind::Boon:          return "boon";
            case OrderKind::Gate:          return "gate";
            case OrderKind::PullWalk:      return "pull_walk";
            case OrderKind::Recovery:      return "recovery";
            case OrderKind::Prep:          return "prep";
            case OrderKind::Shelter:       return "shelter";
            case OrderKind::Cross:         return "cross";
            case OrderKind::Hold:          return "hold";
            case OrderKind::Pull:          return "pull";
            case OrderKind::Forces:        return "forces";
            case OrderKind::PullChain:     return "pull_chain";
            case OrderKind::Passage:       return "passage";
            case OrderKind::Place:         return "place";
            case OrderKind::Burst:         return "burst";
            case OrderKind::Guard:         return "guard";
            case OrderKind::Blow:          return "blow";
        }
        return "unknown";
    }

    char const* KeystoneStepName(KeystoneStep step)
    {
        switch (step)
        {
            case KeystoneStep::Walk:       return "walk";
            case KeystoneStep::Buff:       return "buff";
            case KeystoneStep::Consume:    return "consume";
            case KeystoneStep::Eat:        return "eat";
            case KeystoneStep::Drink:      return "drink";
            case KeystoneStep::ReadyCheck: return "ready_check";
            case KeystoneStep::Answer:     return "answer";
            case KeystoneStep::Countdown:  return "countdown";
            case KeystoneStep::Insert:     return "insert";
        }
        return "unknown";
    }

    char const* RecoveryStepName(RecoveryStep step)
    {
        switch (step)
        {
            case RecoveryStep::Dead:    return "dead";
            case RecoveryStep::RunBack: return "run_back";
            case RecoveryStep::Regroup: return "regroup";
            case RecoveryStep::Join:    return "join";
        }
        return "unknown";
    }

    char const* PrepStepName(PrepStep step)
    {
        switch (step)
        {
            case PrepStep::Quest: return "quest";
            case PrepStep::Take:  return "take";
            case PrepStep::Hold:  return "hold";
            case PrepStep::Spot:  return "spot";
        }
        return "unknown";
    }

    char const* GateStepName(GateStep step)
    {
        switch (step)
        {
            case GateStep::Walk: return "walk";
            case GateStep::Use:  return "use";
        }
        return "unknown";
    }

    char const* CrossStepName(CrossStep step)
    {
        switch (step)
        {
            case CrossStep::Approach: return "approach";
            case CrossStep::Hop:      return "hop";
        }
        return "unknown";
    }

    char const* ChainStepName(ChainStep step)
    {
        switch (step)
        {
            case ChainStep::Tag:   return "tag";
            case ChainStep::Wait:  return "wait";
            case ChainStep::Stack: return "stack";
        }
        return "unknown";
    }

    char const* PositionRoleName(PositionRole role)
    {
        switch (role)
        {
            case PositionRole::WalkOut: return "walk_out";
            case PositionRole::Tank:    return "tank";
            case PositionRole::Melee:   return "melee";
            case PositionRole::Ranged:  return "ranged";
            case PositionRole::Healer:  return "healer";
            case PositionRole::Spread:  return "spread";
            case PositionRole::Stack:   return "stack";
            case PositionRole::Pair:    return "pair";
            case PositionRole::Gather:  return "gather";
        }
        return "unknown";
    }

    char const* MemberRoleName(MemberRole role)
    {
        switch (role)
        {
            case MemberRole::Tank:   return "tank";
            case MemberRole::Healer: return "healer";
            case MemberRole::Damage: return "damage";
        }
        return "unknown";
    }

    char const* TankRoleName(TankRole role)
    {
        switch (role)
        {
            case TankRole::Hold:  return "hold";
            case TankRole::Taunt: return "taunt";
            case TankRole::Soak:  return "soak";
            case TankRole::Home:  return "home";
            case TankRole::At:    return "at";
        }
        return "unknown";
    }

    char const* StateName(OrderState state)
    {
        switch (state)
        {
            case OrderState::Issued:    return "issued";
            case OrderState::Accepted:  return "accepted";
            case OrderState::Refused:   return "refused";
            case OrderState::Fired:     return "fired";
            case OrderState::Landed:    return "landed";
            case OrderState::Missed:    return "missed";
            case OrderState::Expired:   return "expired";
            case OrderState::Cancelled: return "cancelled";
        }
        return "unknown";
    }

    char const* ReasonName(Reason reason)
    {
        switch (reason)
        {
            case Reason::None:             return "";
            case Reason::Cooldown:         return "cooldown";
            case Reason::Range:            return "range";
            case Reason::LineOfSight:      return "line_of_sight";
            case Reason::Direction:        return "direction";
            case Reason::Stunned:          return "stunned";
            case Reason::Silenced:         return "silenced";
            case Reason::Pacified:         return "pacified";
            case Reason::Dead:             return "dead";
            case Reason::Resource:         return "resource";
            case Reason::NotKnown:         return "not_known";
            case Reason::TargetDead:       return "target_dead";
            case Reason::Busy:             return "busy";
            case Reason::Unknown:          return "unknown";
            case Reason::CastEnded:        return "cast_ended";
            case Reason::CasterDead:       return "caster_dead";
            case Reason::OtherInterrupt:   return "other_interrupt";
            case Reason::OtherOrder:       return "other_order";
            case Reason::NotCast:          return "not_cast";
            case Reason::TargetGone:       return "target_gone";
            case Reason::WindowClosed:     return "window_closed";
            case Reason::NeedGone:         return "need_gone";
            case Reason::Covered:          return "covered";
            case Reason::Deadline:         return "deadline";
            case Reason::NotCasting:       return "not_casting";
            case Reason::NotInterruptible: return "not_interruptible";
            case Reason::Immune:           return "immune";
            case Reason::DiminishImmune:   return "diminish_immune";
            case Reason::Miss:             return "miss";
            case Reason::NoOutcome:        return "no_outcome";
            case Reason::Own:              return "own";
            case Reason::Hazard:           return "hazard";
            case Reason::NoCharge:         return "no_charge";
            case Reason::Sated:            return "sated";
            case Reason::Held:             return "held";
            case Reason::Interference:     return "interference";
        }
        return "unknown";
    }

    char const* VerbName(Verb verb)
    {
        switch (verb)
        {
            case Verb::Slow:      return "slow";
            case Verb::Root:      return "root";
            case Verb::Stun:      return "stun";
            case Verb::Knockback: return "knockback";
            case Verb::Grip:      return "grip";
            default:              return "unknown";
        }
    }

    char const* TargetRoleName(TargetRole role)
    {
        switch (role)
        {
            case TargetRole::Focus: return "focus";
            case TargetRole::Add:   return "add";
            case TargetRole::Hold:  return "hold";
            case TargetRole::Guard: return "guard";
            case TargetRole::Escort: return "escort";
        }
        return "unknown";
    }

    char const* WindowKindName(WindowKind kind)
    {
        switch (kind)
        {
            case WindowKind::RaidCooldown: return "raid_cooldown";
            case WindowKind::GroupDeadly:  return "group_deadly";
        }
        return "unknown";
    }

    char const* NeedName(NeedKind kind)
    {
        switch (kind)
        {
            case NeedKind::Deadly: return "deadly";
            case NeedKind::Asked:  return "asked";
        }
        return "unknown";
    }

    // ---- Board ------------------------------------------------------------------------------------------------------

    Order* Board::Find(uint64 id)
    {
        for (Order& order : _orders)
            if (order.Id == id)
                return &order;
        return nullptr;
    }

    Order const* Board::Find(uint64 id) const
    {
        for (Order const& order : _orders)
            if (order.Id == id)
                return &order;
        return nullptr;
    }

    void Board::SetState(Order& order, OrderState state, Reason why, uint32 nowMs)
    {
        order.State = state;
        order.Why = why;
        order.StateMs = nowMs;
        _changes.push_back(order);
        if (state == OrderState::Refused && _refusals.size() < 256)
            _refusals.push_back(order);
        if (_observer)
            _observer(order);
    }

    bool Board::Ack(uint64 id, Reason refusal, uint32 nowMs)
    {
        Order* const order = Find(id);
        if (!order || order->Why == Reason::Own)
            return false;
        if (refusal == Reason::None)
        {
            if (order->State != OrderState::Issued)
                return false;
            SetState(*order, OrderState::Accepted, Reason::None, nowMs);
            return true;
        }
        if (!IsUnfired(order->State))
            return false;
        SetState(*order, OrderState::Refused, refusal, nowMs);
        return true;
    }

    Order& Board::Add(Order order)
    {
        order.Id = _nextId++;
        _orders.push_back(std::move(order));
        return _orders.back();
    }

    Order& Board::Issue(Order order, uint32 nowMs)
    {
        order.IssuedMs = nowMs;
        Order& added = Add(std::move(order));
        if (_linker)
            _linker(added);
        SetState(added, OrderState::Issued, Reason::None, nowMs);
        return added;
    }

    std::vector<Order> Board::TakeRefusals()
    {
        std::vector<Order> refusals;
        refusals.swap(_refusals);
        return refusals;
    }

    std::vector<Change> Board::TakeChanges()
    {
        std::vector<Change> changes;
        changes.swap(_changes);
        return changes;
    }

    // ---- the rules between kinds -----------------------------------------------------------------------------------

    bool BusyForOtherKind(Board const& board, ObjectGuid bot, OrderKind own)
    {
        for (Order const& order : board.All())
            if (order.Bot == bot && order.Kind != OrderKind::Kick && order.Kind != OrderKind::Soak && order.Kind != OrderKind::WalkOut
                && order.Kind != OrderKind::Stand && order.Kind != OrderKind::Spread && order.Kind != OrderKind::Stack
                && order.Kind != OrderKind::Gate
                && order.Kind != OrderKind::Target && order.Kind != OrderKind::Tank && order.Kind != OrderKind::Defensive
                && order.Kind != OrderKind::Keystone && order.Kind != OrderKind::Boon && order.Kind != OrderKind::PullWalk
                && order.Kind != OrderKind::Recovery && order.Kind != OrderKind::Prep && order.Kind != OrderKind::Shelter
                && order.Kind != OrderKind::Cross && order.Kind != OrderKind::Hold && order.Kind != OrderKind::Pull
                && order.Kind != OrderKind::Forces && order.Kind != OrderKind::PullChain && order.Kind != OrderKind::Passage
                && order.Kind != OrderKind::Place && order.Kind != OrderKind::Burst && order.Kind != OrderKind::Guard && order.Kind != OrderKind::Blow
                && order.Kind != own
                && IsUnfired(order.State))
                return true;
        return false;
    }

    bool StunCoversKick(Board const& board, ObjectGuid caster, uint32 deadlineMs, bool held)
    {
        for (Order const& order : board.Of(OrderKind::Tactic))
        {
            if (order.Target != caster || order.Tactic.Verb != Verb::Stun)
                continue;
            switch (order.State)
            {
                case OrderState::Fired:
                    return true;
                case OrderState::Landed:
                    if (held)
                        return true;
                    break;
                case OrderState::Accepted:
                    if (Diff(order.Tactic.FireAtMs + order.Tactic.CastMs, deadlineMs) < 0)
                        return true;
                    break;
                default:
                    break;
            }
        }
        return false;
    }
}
