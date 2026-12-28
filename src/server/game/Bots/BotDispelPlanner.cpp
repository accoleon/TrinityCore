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


#include "BotDispelPlanner.h"
#include <algorithm>
#include <bit>
#include <cmath>

namespace BotDispelPlan
{
    namespace
    {
        /// An order the planner gave that is still to fire or to land (an own cast is a record, never open).
        bool OpenOrder(Order const& order)
        {
            return order.Why != Reason::Own && IsOpen(order.State);
        }

        bool SameApplication(Order const& order, ObjectGuid bearer, uint32 aura, ObjectGuid caster)
        {
            return order.Target == bearer && order.Dispel.Aura == aura && order.Dispel.AuraCaster == caster;
        }

        /// The cure of itself \a agent can cast now against \a type, null when none.
        Dispeller const* OwnCureFor(Agent const& agent, uint8 type)
        {
            for (Dispeller const& spell : agent.Spells)
                if (spell.OwnOnly && spell.Usable && !spell.ReadyInMs && (spell.TypeMask & (1u << type)))
                    return &spell;
            return nullptr;
        }

        /// Whether \a spell cures another member's aura of \a type, ready or not.
        bool CuresOthers(Dispeller const& spell, uint8 type)
        {
            return !spell.OwnOnly && spell.GroupRadiusYd <= 0.0f && (spell.TypeMask & (1u << type)) != 0;
        }

        /// The first dispel spell of \a agent for any member that covers \a type and is ready (the one covering the fewest types first),
        /// null when none.
        Dispeller const* SpellFor(Agent const& agent, uint8 type)
        {
            Dispeller const* best = nullptr;
            for (Dispeller const& spell : agent.Spells)
            {
                if (spell.ReadyInMs || !CuresOthers(spell, type))
                    continue;
                if (!best || std::popcount(spell.TypeMask) < std::popcount(best->TypeMask)
                    || (std::popcount(spell.TypeMask) == std::popcount(best->TypeMask) && spell.Spell < best->Spell))
                    best = &spell;
            }
            return best;
        }

        float DistanceTo(Agent const& agent, ObjectGuid member)
        {
            for (Reach const& reach : agent.InReach)
                if (reach.Member == member)
                    return reach.DistanceYd;
            return -1.0f;
        }
    }

    // ---- Snapshot ---------------------------------------------------------------------------------------------------

    Application const* Snapshot::FindApplication(ObjectGuid bearer, uint32 aura, ObjectGuid caster) const
    {
        for (Application const& application : Applications)
            if (application.Bearer == bearer && application.Aura == aura && application.Caster == caster)
                return &application;
        return nullptr;
    }

    bool Light(Need const& need, Config const& config)
    {
        return need.HealthStacks && !need.Fronts && need.LoweredPct < config.DealerLoweredPct && need.LossPct < config.HeavyLossPct && need.HitRisk < 1.0f;
    }

    /// A bearer a coming strike leaves less than this of its maximum health falls to anything beside it.
    constexpr float STRUCK_DOWN_PCT = 25.0f;

    bool LifeAtStake(Need const& need, Config const& config)
    {
        return (need.HitRisk >= 1.0f && need.HitLeftPct < STRUCK_DOWN_PCT && need.HitCleanPct > 0.0f)
            || (need.LossPct >= config.HeavyLossPct && need.UnservedPct <= 0.0f);
    }

    bool Deadly(Need const& need, Config const& config)
    {
        return need.HitRisk >= 1.0f || (need.LossPct >= config.HeavyLossPct && need.LeftPct <= 0.0f);
    }

    Crosser WhoCrosses(Side const& dispeller, Side const& bearer)
    {
        bool const dispellerWalks = dispeller.Walks && !dispeller.Tank;
        bool const bearerWalks = bearer.Walks && !bearer.Tank;
        if (!dispellerWalks || !bearerWalks)
            return dispellerWalks ? Crosser::Dispeller : bearerWalks ? Crosser::Bearer : Crosser::None;
        if (dispeller.Mates != bearer.Mates)
            return dispeller.Mates < bearer.Mates ? Crosser::Dispeller : Crosser::Bearer;
        return dispeller.Inside ? Crosser::Bearer : Crosser::Dispeller;
    }

    bool WorthOwnCure(Need const& need, Config const& config)
    {
        return Deadly(need, config) || need.LossPct >= config.HeavyLossPct || need.LoweredPct >= config.DealerLoweredPct;
    }

    // ---- Lane -------------------------------------------------------------------------------------------------------

    Order* Lane::Find(uint64 id)
    {
        Order* const order = _board.Find(id);
        return order && order->Kind == OrderKind::Dispel ? order : nullptr;
    }

    uint64 Lane::Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, ObjectGuid target, std::string const& targetName,
        uint32 spell, uint32 nowMs)
    {
        for (Order& order : _board.Of(OrderKind::Dispel))
        {
            if (order.Bot != bot || order.Spell != spell || order.Target != target || order.Why == Reason::Own || !IsUnfired(order.State))
                continue;
            order.Dispel.FiredMs = nowMs;
            _board.SetState(order, OrderState::Fired, Reason::None, nowMs);
            // A group cure's pulses are its totem's: the order is done with the cast.
            if (FindGroupCure(spell))
            {
                _board.SetState(order, OrderState::Landed, Reason::None, nowMs);
                return order.Id;
            }
            if (order.Dispel.OutcomeSeen)
                _board.SetState(order, order.Dispel.Outcome == Reason::None ? OrderState::Landed : OrderState::Missed, order.Dispel.Outcome, nowMs);
            return order.Id;
        }
        // The effect of an instant cast ran inside the cast call: its own record is already closed.
        for (Order& order : _board.Of(OrderKind::Dispel))
            if (order.Why == Reason::Own && order.Bot == bot && order.Spell == spell && order.Target == target && order.Dispel.OutcomeSeen
                && Diff(nowMs, order.Dispel.FiredMs) <= 200)
                return order.Id;
        Order own;
        own.Kind = OrderKind::Dispel;
        own.Party = party;
        own.Bot = bot;
        own.BotName = botName;
        own.Target = target;
        own.Dispel.TargetName = targetName;
        own.Spell = spell;
        own.IssuedMs = nowMs;
        own.Dispel.FiredMs = nowMs;
        Order& added = _board.Add(std::move(own));
        _board.SetState(added, OrderState::Fired, Reason::Own, nowMs);
        return added.Id;
    }

    uint64 Lane::Outcome(ObjectGuid bot, std::string const& botName, ObjectGuid party, uint32 spell, ObjectGuid bearer,
        std::string const& bearerName, std::vector<Attempt> const& attempts, uint32 nowMs, bool triggered, bool human)
    {
        Order* order = nullptr;
        for (Order& candidate : _board.Of(OrderKind::Dispel))
            if (candidate.Bot == bot && candidate.Spell == spell && candidate.Target == bearer && OpenOrder(candidate)
                && candidate.State != OrderState::Issued && (!order || candidate.Id > order->Id))
                order = &candidate;
        if (triggered)
            order = nullptr;
        // The result of the cast on the order's aura: removed, resisted, or not among the auras the cast tried.
        auto const resultFor = [&](Order const& of)
        {
            for (Attempt const& attempt : attempts)
                if (attempt.Aura == of.Dispel.Aura && attempt.Caster == of.Dispel.AuraCaster)
                    return attempt.Removed ? Reason::None : Reason::Miss;
            return Reason::NoOutcome;
        };
        // Another bot's order on an aura this cast removed has nothing left to do.
        auto const closeOthers = [&](uint64 keep)
        {
            for (Attempt const& attempt : attempts)
                if (attempt.Removed)
                    for (Order& other : _board.Of(OrderKind::Dispel))
                        if (other.Id != keep && OpenOrder(other) && !other.Dispel.OutcomeSeen
                            && SameApplication(other, bearer, attempt.Aura, attempt.Caster))
                            _board.SetState(other, OrderState::Cancelled, human ? Reason::Covered : Reason::NeedGone, nowMs);
        };
        if (order)
        {
            closeOthers(order->Id);
            Reason const result = resultFor(*order);
            if (order->State == OrderState::Accepted)
            {
                // The effect ran inside the cast call: the fire that follows closes the order.
                order->Dispel.OutcomeSeen = true;
                order->Dispel.Outcome = result;
                return order->Id;
            }
            _board.SetState(*order, result == Reason::None ? OrderState::Landed : OrderState::Missed, result, nowMs);
            return order->Id;
        }
        closeOthers(0);
        // A triggered dispel (a passive proc such as Soul Cleanse) is no cast of the bot's rotation: it takes no record.
        if (triggered)
            return 0;
        // A fired own cast of this bot waits for its outcome here.
        for (Order& own : _board.Of(OrderKind::Dispel))
            if (own.Why == Reason::Own && own.Bot == bot && own.Spell == spell && own.Target == bearer && own.State == OrderState::Fired
                && !own.Dispel.OutcomeSeen)
            {
                own.Dispel.OutcomeSeen = true;
                bool removed = false;
                for (Attempt const& attempt : attempts)
                    removed = removed || attempt.Removed;
                _board.SetState(own, removed ? OrderState::Landed : OrderState::Missed, Reason::Own, nowMs);
                return own.Id;
            }
        // No order and no fired own record: the cast is recorded as the bot's own, closed at once (its fire follows).
        Order own;
        own.Kind = OrderKind::Dispel;
        own.Party = party;
        own.Bot = bot;
        own.BotName = botName;
        own.Target = bearer;
        own.Dispel.TargetName = bearerName;
        own.Spell = spell;
        own.IssuedMs = nowMs;
        own.Dispel.FiredMs = nowMs;
        own.Dispel.OutcomeSeen = true;
        bool removed = false;
        for (Attempt const& attempt : attempts)
        {
            removed = removed || attempt.Removed;
            if (!own.Dispel.Aura)
            {
                own.Dispel.Aura = attempt.Aura;
                own.Dispel.AuraCaster = attempt.Caster;
            }
        }
        Order& added = _board.Add(std::move(own));
        _board.SetState(added, OrderState::Fired, Reason::Own, nowMs);
        _board.SetState(added, removed ? OrderState::Landed : OrderState::Missed, Reason::Own, nowMs);
        return added.Id;
    }

    void Lane::AuraEnded(ObjectGuid bearer, uint32 aura, ObjectGuid caster, bool bearerDied, uint32 nowMs)
    {
        for (Order& order : _board.Of(OrderKind::Dispel))
            if (OpenOrder(order) && !order.Dispel.OutcomeSeen && SameApplication(order, bearer, aura, caster))
                _board.SetState(order, OrderState::Cancelled, bearerDied ? Reason::TargetGone : Reason::NeedGone, nowMs);
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        for (Order& order : _board.Of(OrderKind::Dispel))
        {
            if (order.Why == Reason::Own || !IsOpen(order.State) || order.Dispel.OutcomeSeen)
                continue;
            Member const* const member = snapshot.FindMember(order.Target);
            if (IsUnfired(order.State))
            {
                Agent const* const agent = snapshot.FindAgent(order.Bot);
                if (!agent || !agent->Alive)
                {
                    _board.SetState(order, OrderState::Refused, agent ? Reason::Dead : Reason::Unknown, now);
                    continue;
                }
                if (!member || !member->Alive)
                {
                    _board.SetState(order, OrderState::Cancelled, Reason::TargetGone, now);
                    continue;
                }
                if (!snapshot.FindApplication(order.Target, order.Dispel.Aura, order.Dispel.AuraCaster))
                {
                    _board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
                    continue;
                }
                if (order.State == OrderState::Issued && Diff(now, order.IssuedMs) > int64(config.AckTimeoutMs))
                {
                    _board.SetState(order, OrderState::Refused, Reason::Unknown, now);
                    continue;
                }
                // The executor refuses an accepted order its row does not cast; one it never answers again expires.
                if (order.State == OrderState::Accepted && Diff(now, order.StateMs) > int64(config.FireTimeoutMs + config.AckTimeoutMs))
                    _board.SetState(order, OrderState::Expired, Reason::Deadline, now);
                continue;
            }
            // Fired: the effect hook is the outcome; the aura gone first, or no outcome in time, closes it.
            if (!member || !member->Alive)
                _board.SetState(order, OrderState::Cancelled, Reason::TargetGone, now);
            else if (!snapshot.FindApplication(order.Target, order.Dispel.Aura, order.Dispel.AuraCaster))
                _board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
            else if (Diff(now, order.Dispel.FiredMs) > int64(config.OutcomeMs))
                _board.SetState(order, OrderState::Missed, Reason::NoOutcome, now);
        }
        _board.EraseIf([&](Order const& order)
        {
            return order.Kind == OrderKind::Dispel && (!IsOpen(order.State) || order.Why == Reason::Own)
                && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
    }

    void Lane::Commit(Snapshot const& snapshot, std::vector<Order> orders, std::vector<Need> needs)
    {
        _state.Needs = std::move(needs);
        _state.Parties = snapshot.Parties;
        for (Order& order : orders)
            _board.Issue(std::move(order), snapshot.NowMs);
    }

    Crossing const* Lane::CrossingOf(ObjectGuid bot) const
    {
        auto const found = std::find_if(_state.Crossings.begin(), _state.Crossings.end(), [bot](Crossing const& one) { return one.Walker() == bot; });
        return found != _state.Crossings.end() ? &*found : nullptr;
    }

    int64 Lane::DueMs(ObjectGuid bearer, uint32 aura, uint32 nowMs, Config const& config) const
    {
        auto const need = std::find_if(_state.Needs.begin(), _state.Needs.end(), [&](Need const& one) { return one.Bearer == bearer && one.Aura == aura; });
        if (need == _state.Needs.end())
            return 1;
        if (!need->RemovedMs)
            return 0;
        Order const* open = nullptr;
        std::vector<ObjectGuid> failed;
        for (Order const& order : Orders())
        {
            if (order.Why == Reason::Own || !SameApplication(order, bearer, aura, need->Caster) || order.Dispel.NeedSinceMs != need->SinceMs)
                continue;
            if (IsOpen(order.State))
                open = &order;
            else if (BotOrder::IsFailed(order.State))
                failed.push_back(order.Bot);
        }
        if (open ? Diff(nowMs, open->IssuedMs) > int64(config.LateMs) || std::find(failed.begin(), failed.end(), open->Bot) != failed.end() : !failed.empty())
            return 0;
        return std::max<int64>(1, Diff(need->RemovedMs, nowMs));
    }

    float Lane::LossOf(Order const& order) const
    {
        for (Need const& need : _state.Needs)
            if (SameApplication(order, need.Bearer, need.Aura, need.Caster))
                return need.LossPct;
        return 0.0f;
    }

    bool Lane::OnlyLight(ObjectGuid bearer, Config const& config) const
    {
        bool any = false;
        for (Need const& need : _state.Needs)
            if (need.Bearer == bearer && need.Type != TYPE_BLEED)
            {
                if (!Light(need, config))
                    return false;
                any = true;
            }
        return any;
    }

    bool Lane::Planned(ObjectGuid party) const
    {
        return std::find(_state.Parties.begin(), _state.Parties.end(), party) != _state.Parties.end();
    }

    Order const* Lane::OpenOrderOn(ObjectGuid bearer, uint32 nowMs, uint32 inFlightMs) const
    {
        Order const* found = nullptr;
        for (Order const& order : Orders())
        {
            if (order.Target != bearer)
                continue;
            bool const open = order.Why == Reason::Own ? (order.State == OrderState::Fired && Diff(nowMs, order.Dispel.FiredMs) <= int64(inFlightMs))
                : IsOpen(order.State);
            if (open && (!found || order.Id > found->Id))
                found = &order;
        }
        return found;
    }

    bool Lane::Claimed(ObjectGuid bearer, uint32 nowMs, Config const& config) const
    {
        if (OpenOrderOn(bearer, nowMs, config.OutcomeMs))
            return true;
        for (Need const& need : _state.Needs)
            if (need.Bearer == bearer && (need.Gathers || need.WaitMs))
                return true;
            else if (need.Bearer == bearer && !need.NoCandidate && Diff(nowMs, need.SinceMs) < int64(config.GraceMs))
                return true;
        return false;
    }

    // ---- Planner ----------------------------------------------------------------------------------------------------

    uint32 StruckLeftMs(std::vector<Struck> const& struck, ObjectGuid bearer)
    {
        uint32 left = 0;
        for (Struck const& member : struck)
            if (member.Member != bearer && member.LossPct >= member.HealthPct)
                left = std::max(left, member.EndsMs);
        return left;
    }

    uint32 HealsFirstMs(Application const& application, Config const& config)
    {
        if (application.LowersHealth)
            return 0;
        bool const struckDown = application.HitRisk >= 1.0f && application.HitLeftPct < STRUCK_DOWN_PCT && application.HitCleanPct > 0.0f;
        uint32 const burst = application.BurstLossPct < config.BurstHealPct && !struckDown ? application.BurstMs : 0;
        uint32 const struck = application.LeftPct >= config.StruckSafePct && !(struckDown && application.Healer) ? application.StruckMs : 0;
        return std::max(burst, struck);
    }

    std::vector<Need> FindNeeds(Snapshot const& snapshot, Lane const& lane, Config const& config)
    {
        std::vector<Need> out;
        for (Application const& application : snapshot.Applications)
        {
            if (application.Skip || application.Held)
                continue;
            Member const* const member = snapshot.FindMember(application.Bearer);
            if (!member || !member->Alive)
                continue;
            Need need;
            need.Party = member->Party;
            need.Bearer = application.Bearer;
            need.Aura = application.Aura;
            need.Caster = application.Caster;
            need.Type = application.Type;
            need.SinceMs = snapshot.NowMs;
            need.HealthStacks = application.LowersHealth ? std::max<uint8>(1, application.Stacks) : 0;
            need.LoweredPct = application.LoweredPct;
            need.LossPct = application.LossPct;
            need.LeftPct = application.LeftPct;
            need.UnservedPct = application.LeftPct + application.LossPct - application.UnservedLossPct.value_or(application.LossPct);
            need.HitRisk = application.HitRisk;
            need.HitLeftPct = application.HitLeftPct;
            need.HitCleanPct = application.HitCleanPct;
            need.Healer = application.Healer;
            need.Exposed = application.Exposed || application.Fronts;
            need.Fronts = application.Fronts;
            need.Gathers = application.Gathers;
            need.OpenMs = application.OpenMs;
            need.WaitMs = HealsFirstMs(application, config);
            need.SelfCure = application.SelfCure && application.LossPct >= config.SelfCureLossPct;
            for (Need const& previous : lane.Needs())
                if (previous.Bearer == need.Bearer && previous.Aura == need.Aura && previous.Caster == need.Caster)
                {
                    need.SinceMs = previous.SinceMs;
                    break;
                }
            out.push_back(need);
        }
        return out;
    }

    namespace
    {
        /// The needs in the order they are served: the deadly ones; the healer's own, where its life hangs on the cure; the bearers whose maximum health two or more stacks lower, the most stacks first;
        /// the bearer whose life hangs on the cure;
        /// the auras that take `HeavyLossPct` or more, the bearer with the least health left once a cure spent on
        /// another is back first; one stack on an exposed bearer; the need open longest.
        /// Of two bearers alike whose maximum health is lowered the one that carries the pack goes first.
        std::vector<Need*> InOrder(std::vector<Need>& needs, Config const& config)
        {
            std::vector<Need*> ordered;
            for (Need& need : needs)
                ordered.push_back(&need);
            std::stable_sort(ordered.begin(), ordered.end(), [&](Need const* a, Need const* b)
            {
                auto const stacksOf = [](Need const& need) { return need.HealthStacks > 1 ? need.HealthStacks + (need.Exposed ? EXPOSED_STACKS : 0) : 0; };
                int32 const stacksA = stacksOf(*a), stacksB = stacksOf(*b);
                bool const deadlyA = Deadly(*a, config), deadlyB = Deadly(*b, config);
                if (deadlyA != deadlyB)
                    return deadlyA;
                bool const stakeA = LifeAtStake(*a, config), stakeB = LifeAtStake(*b, config);
                if (bool const healerA = a->Healer && stakeA, healerB = b->Healer && stakeB; healerA != healerB)
                    return healerA;
                if (stacksA != stacksB)
                    return stacksA > stacksB;
                if (stacksA && a->Fronts != b->Fronts)
                    return a->Fronts;
                // The bearer that dies without the cure, before one the aura costs more health but not its life and one that dies with the cure too.
                if (stakeA != stakeB)
                    return stakeA;
                // The bearer the aura costs most at the hits to come, by whole steps: two alike are left to the rules below.
                if (int32 const riskA = int32(a->HitRisk), riskB = int32(b->HitRisk); riskA != riskB)
                    return riskA > riskB;
                bool const heavyA = a->LossPct >= config.HeavyLossPct, heavyB = b->LossPct >= config.HeavyLossPct;
                if (heavyA != heavyB)
                    return heavyA;
                if (heavyA && a->UnservedPct != b->UnservedPct)
                    return a->UnservedPct < b->UnservedPct;
                if (bool const exposedA = a->HealthStacks && a->Exposed, exposedB = b->HealthStacks && b->Exposed; exposedA != exposedB)
                    return exposedA;
                if (bool const frontsA = a->HealthStacks && a->Fronts, frontsB = b->HealthStacks && b->Fronts; frontsA != frontsB)
                    return frontsA;
                return After(b->SinceMs, a->SinceMs);
            });
            return ordered;
        }

        /// Whether \a need's bearer is to spend its own cure on it, with \a spent the bots and \a served the bearers this plan has ordered: the
        /// healers' cures that could answer it are no more than the other bearers with a need as grave and no cure of their own.
        bool OwnCureNow(Need const& need, std::vector<Need*> const& needs, Snapshot const& snapshot, Lane const& lane, Config const& config,
            std::vector<ObjectGuid> const& spent, std::vector<ObjectGuid> const& served, std::vector<ObjectGuid> const& failed)
        {
            auto const has = [](std::vector<ObjectGuid> const& list, ObjectGuid guid) { return std::find(list.begin(), list.end(), guid) != list.end(); };
            auto const healerCovers = [&](uint8 type, ObjectGuid bearer, bool ready)
            {
                uint32 count = 0;
                for (Agent const& agent : snapshot.Agents)
                {
                    if (!agent.Healer || agent.Party != need.Party || !agent.Alive)
                        continue;
                    if (ready && (!agent.CanAct || has(spent, agent.Bot) || has(failed, agent.Bot)
                        || (agent.Bot != bearer && DistanceTo(agent, bearer) < 0.0f)))
                        continue;
                    if (std::any_of(agent.Spells.begin(), agent.Spells.end(), [&](Dispeller const& spell)
                        { return CuresOthers(spell, type) && (!ready || spell.ReadyInMs <= config.OwnCureWaitMs); }))
                        ++count;
                }
                return count;
            };
            uint32 const cures = healerCovers(need.Type, need.Bearer, true);
            if (!cures)
                return true;
            std::vector<ObjectGuid> others;
            for (Need const* const other : needs)
            {
                if (other->Bearer == need.Bearer || other->Party != need.Party || other->Gathers || has(others, other->Bearer) || has(served, other->Bearer)
                    || !WorthOwnCure(*other, config) || lane.OpenOrderOn(other->Bearer, snapshot.NowMs, config.OutcomeMs)
                    || !healerCovers(other->Type, other->Bearer, false))
                    continue;
                Agent const* const agent = snapshot.FindAgent(other->Bearer);
                if (!agent || !OwnCureFor(*agent, other->Type))
                    others.push_back(other->Bearer);
            }
            return cures <= others.size();
        }

        /// Whether \a need is a bleed that the healer heals: its bearer stands well, no other member bears a bleed as heavy, and another member that
        /// can act heals it from where it stands.
        bool HealersBleed(Need const& need, std::vector<Need*> const& needs, Snapshot const& snapshot, Config const& config)
        {
            if (need.Type != TYPE_BLEED || need.HitRisk >= 1.0f || need.LeftPct + need.LossPct <= config.HealersBleedPct)
                return false;
            if (std::ranges::any_of(needs, [&](Need const* other)
                { return other->Party == need.Party && other->Type == TYPE_BLEED && other->Bearer != need.Bearer && WorthOwnCure(*other, config); }))
                return false;
            return std::ranges::any_of(snapshot.Agents, [&](Agent const& agent)
                { return agent.Healer && agent.Party == need.Party && agent.Alive && agent.CanAct && agent.Bot != need.Bearer && DistanceTo(agent, need.Bearer) >= 0.0f; });
        }

        bool LeftToSelf(Need const& need, uint32 now, Config const& config)
        {
            return need.SelfCure && Diff(now, need.SinceMs) < int64(config.SelfCureMs);
        }
    }

    void Lane::Yield(Snapshot const& snapshot, std::vector<Need> const& needs, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Need> sorted = needs;
        std::vector<Need*> const ordered = InOrder(sorted, config);
        for (Order& order : _board.Of(OrderKind::Dispel))
        {
            if (order.Why == Reason::Own || !IsUnfired(order.State) || order.Dispel.OutcomeSeen || FindGroupCure(order.Spell))
                continue;
            Agent const* const agent = snapshot.FindAgent(order.Bot);
            auto const served = std::find_if(ordered.begin(), ordered.end(), [&](Need const* need)
                { return SameApplication(order, need->Bearer, need->Aura, need->Caster); });
            if (!agent || !agent->Healer || served == ordered.end())
                continue;
            auto const answers = [&](Agent const& healer, Need const& need)
            {
                return healer.Healer && healer.Party == need.Party && healer.Alive && healer.CanAct && SpellFor(healer, need.Type)
                    && (healer.Bot == need.Bearer || DistanceTo(healer, need.Bearer) >= 0.0f);
            };
            bool const graver = std::any_of(ordered.begin(), served, [&](Need const* need)
            {
                return !need->Gathers && !need->WaitMs && !LeftToSelf(*need, now, config) && Deadly(*need, config)
                    && (need->UnservedPct + config.HeavyLossPct <= (*served)->UnservedPct || (need->Healer && LifeAtStake(*need, config))) && !OpenOrderOn(need->Bearer, now, config.OutcomeMs)
                    && answers(*agent, *need)
                    && std::none_of(snapshot.Agents.begin(), snapshot.Agents.end(), [&](Agent const& other)
                {
                    auto orders = Orders();
                    return other.Bot != agent->Bot && answers(other, *need)
                        && std::none_of(orders.begin(), orders.end(), [&](Order const& held) { return held.Bot == other.Bot && OpenOrder(held); });
                });
            });
            if (graver)
                _board.SetState(order, OrderState::Cancelled, Reason::OtherOrder, now);
        }
    }

    void ProjectRemovals(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Order> const& orders, std::vector<Need>& needs)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<uint32> freeInMs(snapshot.Agents.size(), 0);     // the bot's last expected cure and its recovery
        auto const spend = [&](ObjectGuid bot, uint32 spell, uint32 landInMs)
        {
            for (std::size_t i = 0; i < snapshot.Agents.size(); ++i)
                if (snapshot.Agents[i].Bot == bot)
                    for (Dispeller const& dispeller : snapshot.Agents[i].Spells)
                        if (dispeller.Spell == spell && !dispeller.OwnOnly)
                            freeInMs[i] = std::max(freeInMs[i], landInMs + dispeller.RecoveryMs);
        };
        std::vector<Need*> waiting;
        for (Need* const need : InOrder(needs, config))
        {
            need->RemovedMs = 0;
            if (LeftToSelf(*need, now, config))
                continue;
            Order const* open = nullptr;
            for (Order const& order : lane.Orders())
                if (OpenOrder(order) && SameApplication(order, need->Bearer, need->Aura, need->Caster))
                    open = &order;
            for (Order const& order : orders)
                if (SameApplication(order, need->Bearer, need->Aura, need->Caster))
                    open = &order;
            if (!open)
            {
                waiting.push_back(need);
                continue;
            }
            need->RemovedMs = now + config.LandMs;
            spend(open->Bot, open->Spell, config.LandMs);
        }
        // An own cure takes every aura of its types off its caster at once.
        auto const ownCureOn = [&](Need const& need, Order const& order)
        {
            if (order.Bot != need.Bearer || order.Target != need.Bearer)
                return false;
            Agent const* const agent = snapshot.FindAgent(order.Bot);
            return agent && std::any_of(agent->Spells.begin(), agent->Spells.end(), [&](Dispeller const& spell)
                { return spell.OwnOnly && spell.Spell == order.Spell && (spell.TypeMask & (1u << need.Type)) != 0; });
        };
        for (Need* const need : waiting)
        {
            auto open = lane.Orders();
            if (std::any_of(orders.begin(), orders.end(), [&](Order const& order) { return ownCureOn(*need, order); })
                || std::any_of(open.begin(), open.end(), [&](Order const& order) { return OpenOrder(order) && ownCureOn(*need, order); }))
            {
                need->RemovedMs = now + config.LandMs;
                continue;
            }
            auto const readyIn = [&](std::size_t index, Dispeller const*& spell)
            {
                Agent const& agent = snapshot.Agents[index];
                spell = nullptr;
                if (agent.Party != need->Party || !agent.Alive || (agent.Bot != need->Bearer && DistanceTo(agent, need->Bearer) < 0.0f))
                    return uint32(0);
                for (Dispeller const& dispeller : agent.Spells)
                    if (CuresOthers(dispeller, need->Type) && (!spell || dispeller.ReadyInMs < spell->ReadyInMs))
                        spell = &dispeller;
                return spell ? std::max(spell->ReadyInMs, freeInMs[index]) : 0;
            };
            Agent const* best = nullptr;
            Dispeller const* bestSpell = nullptr;
            uint32 bestIn = 0;
            for (std::size_t i = 0; i < snapshot.Agents.size(); ++i)
            {
                Dispeller const* spell = nullptr;
                uint32 const in = readyIn(i, spell);
                if (spell && (!best || (snapshot.Agents[i].Healer != best->Healer ? snapshot.Agents[i].Healer : in < bestIn)))
                {
                    best = &snapshot.Agents[i];
                    bestSpell = spell;
                    bestIn = in;
                }
            }
            bestIn = std::max(bestIn, need->WaitMs);
            Application const* const application = snapshot.FindApplication(need->Bearer, need->Aura, need->Caster);
            if (!best || !application || (application->RemainingMs >= 0 && bestIn + config.LandMs >= uint32(application->RemainingMs)))
                continue;
            need->RemovedMs = now + bestIn + config.LandMs;
            spend(best->Bot, bestSpell->Spell, bestIn + config.LandMs);
        }
    }

    std::vector<Order> PlanDispels(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Need>& needs)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Order> out;
        std::vector<ObjectGuid> busy;       // bots holding an open order, this plan's included
        std::vector<ObjectGuid> planned;    // bearers ordered this plan
        for (Order const& order : lane.Orders())
            if (OpenOrder(order))
                busy.push_back(order.Bot);

        std::vector<Need*> const ordered = InOrder(needs, config);

        // The group cures: one bot per type and party, while enough bearers wait.
        std::vector<std::pair<ObjectGuid, uint8>> grouped;
        for (Agent const& agent : snapshot.Agents)
        {
            if (!agent.Alive || !agent.CanAct || std::find(busy.begin(), busy.end(), agent.Bot) != busy.end()
                || BotOrder::BusyForOtherKind(lane.Board(), agent.Bot, OrderKind::Dispel))
                continue;
            for (Dispeller const& spell : agent.Spells)
            {
                if (spell.GroupRadiusYd <= 0.0f || spell.ReadyInMs)
                    continue;
                auto orders = lane.Orders();
                bool const failed = std::any_of(orders.begin(), orders.end(), [&](Order const& order)
                {
                    return order.Bot == agent.Bot && order.Spell == spell.Spell && order.Why != Reason::Own
                        && (order.State == OrderState::Refused || order.State == OrderState::Expired)
                        && Diff(now, order.StateMs) < int64(config.RetryHoldMs);
                });
                if (failed)
                    continue;
                Need* first = nullptr;
                std::vector<ObjectGuid> bearers;
                for (Need* const need : ordered)
                {
                    float const distance = need->Bearer == agent.Bot ? 0.0f : DistanceTo(agent, need->Bearer);
                    if (need->Party != agent.Party || !(spell.TypeMask & (1u << need->Type))
                        || std::find(grouped.begin(), grouped.end(), std::pair(need->Party, need->Type)) != grouped.end()
                        || distance < 0.0f || distance > spell.GroupRadiusYd
                        || std::find(bearers.begin(), bearers.end(), need->Bearer) != bearers.end())
                        continue;
                    bearers.push_back(need->Bearer);
                    if (!first && !lane.OpenOrderOn(need->Bearer, now, config.OutcomeMs))
                        first = need;
                }
                Member const* const bearer = first && bearers.size() >= config.GroupBearers ? snapshot.FindMember(first->Bearer) : nullptr;
                if (!bearer)
                    continue;
                Order order;
                order.Kind = OrderKind::Dispel;
                order.Party = first->Party;
                order.Bot = agent.Bot;
                order.BotName = agent.Name;
                order.Target = bearer->Guid;
                order.Spell = spell.Spell;
                order.Dispel.TargetName = bearer->Name;
                order.Dispel.Aura = first->Aura;
                order.Dispel.AuraCaster = first->Caster;
                order.Dispel.Type = first->Type;
                order.Dispel.Tier = agent.Bot == first->Bearer ? 2 : agent.Healer ? 0 : 1;
                order.Dispel.NeedSinceMs = first->SinceMs;
                order.Dispel.LossPct = first->LossPct;
                order.Dispel.LoweredPct = first->LoweredPct;
                order.Dispel.Candidates = 1;
                grouped.emplace_back(first->Party, first->Type);
                busy.push_back(order.Bot);
                planned.push_back(first->Bearer);
                out.push_back(std::move(order));
                break;
            }
        }

        for (Need* const need : ordered)
        {
            need->NoCandidate = false;
            Member const* const bearer = snapshot.FindMember(need->Bearer);
            if (!bearer)
                continue;
            if (need->Gathers)
                continue;
            // The bearer's own cure comes first.
            if (LeftToSelf(*need, now, config))
                continue;
            // A bearer has one open order at a time: another application waits for it.
            if (lane.OpenOrderOn(need->Bearer, now, config.OutcomeMs) || std::find(planned.begin(), planned.end(), need->Bearer) != planned.end())
                continue;

            std::vector<ObjectGuid> failed;
            std::vector<ObjectGuid> waited;     // of those, the ones only their own state kept: asked again when nobody else can
            uint64 replaces = 0;
            uint8 attempt = 0;
            for (Order const& order : lane.Orders())
                if (SameApplication(order, need->Bearer, need->Aura, need->Caster) && order.Dispel.NeedSinceMs == need->SinceMs && order.Why != Reason::Own)
                {
                    if ((order.State == OrderState::Refused || order.State == OrderState::Expired)
                        && Diff(now, order.StateMs) < int64(config.RetryHoldMs))
                    {
                        failed.push_back(order.Bot);
                        if (order.Why == Reason::Busy || order.Why == Reason::Stunned || order.Why == Reason::Silenced || order.Why == Reason::Interference)
                            waited.push_back(order.Bot);
                    }
                    if (order.Id > replaces)
                        replaces = order.Id;
                    ++attempt;
                }

            // The bearer's own long cooldown, when no healer's cure is left for this need.
            if (Agent const* const self = snapshot.FindAgent(need->Bearer); self && self->Alive && !need->OpenMs && WorthOwnCure(*need, config) && !HealersBleed(*need, ordered, snapshot, config)
                && std::find(failed.begin(), failed.end(), self->Bot) == failed.end() && std::find(busy.begin(), busy.end(), self->Bot) == busy.end())
                if (Dispeller const* const own = OwnCureFor(*self, need->Type); own && OwnCureNow(*need, ordered, snapshot, lane, config, busy, planned, failed))
                {
                    Order order;
                    order.Kind = OrderKind::Dispel;
                    order.Party = need->Party;
                    order.Bot = self->Bot;
                    order.BotName = self->Name;
                    order.Target = bearer->Guid;
                    order.Spell = own->Spell;
                    order.Dispel.TargetName = bearer->Name;
                    order.Dispel.Aura = need->Aura;
                    order.Dispel.AuraCaster = need->Caster;
                    order.Dispel.Type = need->Type;
                    order.Dispel.Tier = 2;
                    order.Dispel.NeedSinceMs = need->SinceMs;
                    order.Dispel.LossPct = need->LossPct;
                    order.Dispel.LoweredPct = need->LoweredPct;
                    order.Dispel.Candidates = 1;
                    order.Attempt = attempt;
                    order.Replaces = replaces;
                    planned.push_back(need->Bearer);
                    out.push_back(std::move(order));
                    continue;
                }

            // Heals come before cures (`HealsFirstMs`).
            if (need->WaitMs)
                continue;

            // The party's healer owns the need while it can dispel the type, whether its spell is ready and the bearer in
            // reach or not; a non-healer takes it once it has waited `HealerFirstMs`.
            bool healerOwns = false;
            if (Diff(now, need->SinceMs) < int64(config.HealerFirstMs))
                for (Agent const& agent : snapshot.Agents)
                    if (agent.Healer && agent.Party == need->Party && agent.Subgroup == bearer->Subgroup && agent.Alive && agent.CanAct
                        && std::any_of(agent.Spells.begin(), agent.Spells.end(), [&](Dispeller const& spell) { return CuresOthers(spell, need->Type); }))
                        healerOwns = true;

            // Lowered maximum health makes the party's next hit deadly, and some auras kill by their own ticks: such a need the healer cannot
            // answer now (its spell on cooldown or spent on another bearer, the bearer out of reach) goes to the other dispellers at once.
            if (healerOwns && (need->HealthStacks || Deadly(*need, config)))
                healerOwns = std::any_of(snapshot.Agents.begin(), snapshot.Agents.end(), [&](Agent const& agent)
                {
                    return agent.Healer && agent.Party == need->Party && agent.Alive && agent.CanAct && SpellFor(agent, need->Type)
                        && std::find(busy.begin(), busy.end(), agent.Bot) == busy.end() && std::find(failed.begin(), failed.end(), agent.Bot) == failed.end()
                        && (agent.Bot == need->Bearer || DistanceTo(agent, need->Bearer) >= 0.0f);
                });

            bool const light = Light(*need, config);
            struct Pick { Agent const* Agent; Dispeller const* Spell; float Distance; uint32 LastOrderedMs; };
            std::vector<Pick> tiers[3];
            auto const collect = [&]
            {
                for (Agent const& agent : snapshot.Agents)
                {
                    if (agent.Party != need->Party || !agent.Alive || !agent.CanAct || ((healerOwns || light) && !agent.Healer))
                        continue;
                    if (std::find(busy.begin(), busy.end(), agent.Bot) != busy.end()
                        || std::find(failed.begin(), failed.end(), agent.Bot) != failed.end()
                        || BotOrder::BusyForOtherKind(lane.Board(), agent.Bot, OrderKind::Dispel))
                        continue;
                    Dispeller const* const spell = SpellFor(agent, need->Type);
                    if (!spell)
                        continue;
                    bool const self = agent.Bot == need->Bearer;
                    float const distance = self ? 0.0f : DistanceTo(agent, need->Bearer);
                    if (!self && distance < 0.0f)
                        continue;
                    uint32 last = 0;
                    for (Order const& order : lane.Orders())
                        if (order.Bot == agent.Bot && order.Why != Reason::Own && (!last || After(order.IssuedMs, last)))
                            last = order.IssuedMs;
                    Pick const pick{ &agent, spell, distance, last };
                    if (self)
                        tiers[2].push_back(pick);
                    else if (agent.Healer && agent.Subgroup == bearer->Subgroup)
                        tiers[0].push_back(pick);
                    else
                        tiers[1].push_back(pick);
                }
            };
            collect();
            if (!waited.empty() && tiers[0].empty() && tiers[1].empty() && tiers[2].empty())
            {
                std::erase_if(failed, [&](ObjectGuid bot) { return std::find(waited.begin(), waited.end(), bot) != waited.end(); });
                collect();
            }
            // Tier 0: a healer of the bearer's party, the ones not assigned to a tank first, then the one ordered least
            // recently. Tier 1: the nearest other dispeller of the raid. Tier 2: the bearer itself.
            std::sort(tiers[0].begin(), tiers[0].end(), [](Pick const& a, Pick const& b)
            {
                if (a.Agent->TankAssigned != b.Agent->TankAssigned)
                    return !a.Agent->TankAssigned;
                if (a.LastOrderedMs != b.LastOrderedMs)
                    return !a.LastOrderedMs || (b.LastOrderedMs && After(b.LastOrderedMs, a.LastOrderedMs));
                if (a.Distance != b.Distance)
                    return a.Distance < b.Distance;
                return a.Agent->Name < b.Agent->Name;
            });
            std::sort(tiers[1].begin(), tiers[1].end(), [](Pick const& a, Pick const& b)
            {
                if (a.Distance != b.Distance)
                    return a.Distance < b.Distance;
                return a.Agent->Name < b.Agent->Name;
            });
            std::sort(tiers[2].begin(), tiers[2].end(), [](Pick const& a, Pick const& b) { return a.Agent->Name < b.Agent->Name; });
            uint8 tier = 0;
            while (tier < 3 && tiers[tier].empty())
                ++tier;
            if (tier == 3)
            {
                need->NoCandidate = true;
                continue;
            }
            Pick const& pick = tiers[tier].front();
            Order order;
            order.Kind = OrderKind::Dispel;
            order.Party = need->Party;
            order.Bot = pick.Agent->Bot;
            order.BotName = pick.Agent->Name;
            order.Target = bearer->Guid;
            order.Spell = pick.Spell->Spell;
            order.Dispel.TargetName = bearer->Name;
            order.Dispel.Aura = need->Aura;
            order.Dispel.AuraCaster = need->Caster;
            order.Dispel.Type = need->Type;
            order.Dispel.Tier = tier;
            order.Dispel.NeedSinceMs = need->SinceMs;
            order.Dispel.LossPct = need->LossPct;
            order.Dispel.LoweredPct = need->LoweredPct;
            order.Dispel.Candidates = uint32(tiers[0].size() + tiers[1].size() + tiers[2].size());
            order.Attempt = attempt;
            order.Replaces = replaces;
            busy.push_back(order.Bot);
            planned.push_back(need->Bearer);
            out.push_back(std::move(order));
        }
        return out;
    }

    std::vector<Crossing> PlanCrossings(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Order> const& orders,
        std::vector<Need> const& needs)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Crossing> out;
        auto const engaged = [&out](ObjectGuid guid)
        {
            return std::any_of(out.begin(), out.end(), [guid](Crossing const& one) { return one.Bearer == guid || one.Dispeller == guid; });
        };
        auto const barredFrom = [](Agent const& agent, ObjectGuid bearer) -> Barred const*
        {
            auto const found = std::find_if(agent.Bars.begin(), agent.Bars.end(), [bearer](Barred const& one) { return one.Member == bearer; });
            return found != agent.Bars.end() ? &*found : nullptr;
        };

        auto const crossesFor = [&config](Agent const& healer, uint8 type)
        {
            return std::any_of(healer.Spells.begin(), healer.Spells.end(),
                [&](Dispeller const& spell) { return CuresOthers(spell, type) && spell.ReadyInMs <= config.CrossReadyMs; });
        };

        // The walks under way.
        for (Crossing crossing : lane.Crossings())
        {
            if (crossing.Heals || crossing.Frees)
                continue;
            Agent const* const healer = snapshot.FindAgent(crossing.Dispeller);
            auto const need = std::find_if(needs.begin(), needs.end(), [&](Need const& one)
                { return one.Bearer == crossing.Bearer && one.Aura == crossing.Aura && one.Caster == crossing.Caster; });
            if (need == needs.end() || !healer || !healer->Alive || !healer->CanAct || Diff(now, crossing.SinceMs) > int64(config.CrossMaxMs))
                continue;
            // A cure spent on another member meanwhile: the walk brings none, and the walker is needed where it fights.
            bool const ordered = lane.OpenOrderOn(crossing.Bearer, now, config.OutcomeMs)
                || std::any_of(orders.begin(), orders.end(), [&](Order const& order) { return order.Target == crossing.Bearer; });
            if (!ordered && !crossesFor(*healer, need->Type))
                continue;
            if (Barred const* const bar = barredFrom(*healer, crossing.Bearer))
            {
                if (!(crossing.BearerWalks ? bar->Bearer : bar->Dispeller).Walks)
                {
                    Crosser const who = WhoCrosses(bar->Dispeller, bar->Bearer);
                    if (who == Crosser::None)
                        continue;
                    crossing.BearerWalks = who == Crosser::Bearer;
                }
                crossing.BarAura = bar->Aura;
                crossing.Source = bar->Source;
                crossing.ClearMs = 0;
            }
            else if (!crossing.ClearMs)
                crossing.ClearMs = now ? now : 1;
            // On one side without an order: what keeps the healer from the bearer now is no aura a walk leads out of.
            else if (!ordered && Diff(now, crossing.ClearMs) > int64(config.CrossClearMs))
                continue;
            out.push_back(crossing);
        }

        std::vector<Need> sorted = needs;
        for (Need const* const need : InOrder(sorted, config))
        {
            if (need->Gathers || (!Deadly(*need, config) && need->LossPct < config.HeavyLossPct) || engaged(need->Bearer)
                || lane.OpenOrderOn(need->Bearer, now, config.OutcomeMs)
                || std::any_of(orders.begin(), orders.end(), [&](Order const& order) { return order.Target == need->Bearer; }))
                continue;
            for (Agent const& agent : snapshot.Agents)
            {
                Barred const* const bar = agent.Healer && agent.Party == need->Party && agent.Alive && agent.CanAct && !engaged(agent.Bot)
                    ? barredFrom(agent, need->Bearer) : nullptr;
                if (!bar || !crossesFor(agent, need->Type))
                    continue;
                Crosser const who = WhoCrosses(bar->Dispeller, bar->Bearer);
                if (who == Crosser::None)
                    continue;
                Crossing crossing;
                crossing.Bearer = need->Bearer;
                crossing.Aura = need->Aura;
                crossing.Caster = need->Caster;
                crossing.Dispeller = agent.Bot;
                crossing.BearerWalks = who == Crosser::Bearer;
                crossing.BarAura = bar->Aura;
                crossing.Source = bar->Source;
                crossing.SinceMs = now;
                out.push_back(crossing);
                break;
            }
        }
        return out;
    }

    float ExitYd(float dx, float dy, float dirX, float dirY, float radius)
    {
        float const along = dx * dirX + dy * dirY;
        float const inside = radius * radius - (dx * dx + dy * dy);
        return inside <= 0.0f ? 0.0f : along + std::sqrt(along * along + inside);
    }

    std::optional<Crossing> PlanHealCrossing(ObjectGuid healer, float healerPct, std::vector<Patient> const& patients, Crossing const* under, uint32 nowMs,
        Config const& config)
    {
        if (under && !under->Reaches && (Diff(nowMs, under->SinceMs) > int64(config.CrossMaxMs) || (under->ClearMs && Diff(nowMs, under->ClearMs) > int64(CROSS_HEAL_MS))))
            under = nullptr;
        // The lowest the healer would leave behind.
        float reachedPct = healerPct;
        for (Patient const& patient : patients)
            if (!patient.Bar && !patient.Far)
                reachedPct = std::min(reachedPct, patient.HealthPct);

        Patient const* lowest = nullptr;
        Crosser walker = Crosser::None;
        for (Patient const& patient : patients)
        {
            bool const goesOn = under && under->Bearer == patient.Member;
            // One held out of reach: the healer goes there and stays for it.
            if (patient.Held && (patient.Far || (goesOn && under->Reaches && !patient.Bar)))
            {
                bool const walks = patient.Bar ? patient.Bar->Dispeller.Walks : patient.HealerWalks;
                if (walks && (reachedPct > CROSS_BELOW_PCT || reachedPct > patient.HealthPct) && (!lowest || patient.HealthPct < lowest->HealthPct))
                {
                    lowest = &patient;
                    walker = Crosser::Dispeller;
                }
                continue;
            }
            if (goesOn && under->Reaches && !patient.Bar)
                continue;
            if (!(goesOn ? patient.HealthPct < CROSS_UNTIL_PCT || patient.Falls : patient.Bar && (patient.HealthPct <= CROSS_BELOW_PCT || patient.Falls)))
                continue;
            // On one side the walker holds its place: the other's own order would lead it back over the edge.
            Crosser const who = patient.Bar && patient.Far ? patient.Bar->Bearer.Walks && !patient.Bar->Bearer.Tank ? Crosser::Bearer : Crosser::None
                : patient.Bar ? WhoCrosses(patient.Bar->Dispeller, patient.Bar->Bearer) : under->BearerWalks ? Crosser::Bearer : Crosser::Dispeller;
            if (who == Crosser::None || (who == Crosser::Dispeller && patient.Bar && reachedPct <= CROSS_BELOW_PCT && reachedPct <= patient.HealthPct))
                continue;
            if (!lowest || patient.HealthPct < lowest->HealthPct)
            {
                lowest = &patient;
                walker = who;
            }
        }
        if (!lowest)
            return std::nullopt;
        Crossing crossing;
        if (under && under->Bearer == lowest->Member)
            crossing = *under;
        else
            crossing.SinceMs = nowMs;
        crossing.Heals = true;
        crossing.Bearer = lowest->Member;
        crossing.Dispeller = healer;
        crossing.BearerWalks = walker == Crosser::Bearer;
        crossing.Reaches = lowest->Held && (lowest->Far || crossing.Reaches);
        if (lowest->Bar)
        {
            crossing.BarAura = lowest->Bar->Aura;
            crossing.Source = lowest->Bar->Source;
            crossing.ClearMs = 0;
        }
        else if (!crossing.ClearMs)
            crossing.ClearMs = nowMs ? nowMs : 1;
        return crossing;
    }
}
