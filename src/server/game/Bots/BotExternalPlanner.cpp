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

#include "BotExternalPlanner.h"
#include <algorithm>
#include <optional>

namespace BotExternalPlan
{
    namespace
    {
        /// An order the planner gave that is still to fire or to land (an own cast is a record, never open).
        bool OpenOrder(Order const& order)
        {
            return order.Why != Reason::Own && IsOpen(order.State);
        }

        bool Covered(Member const& member, uint32 nowMs)
        {
            return member.CoverEndMs && After(member.CoverEndMs, nowMs);
        }

        /// The cover answers the member's hits.
        bool Answered(Member const& member, uint32 nowMs)
        {
            return Covered(member, nowMs) && !member.PlannedBeside && !(member.Deadly && member.ThroughCover);
        }
    }

    char const* WaitName(Wait wait)
    {
        switch (wait)
        {
            case Wait::Own:    return "own_defensive";
            case Wait::Heal:   return "heal";
            case Wait::Group:  return "group_cooldown";
            case Wait::Caster: return "caster_falls";
            case Wait::First:  return "first_window";
            case Wait::Kept:   return "kept_for_window";
            case Wait::Busy:   return "caster_busy";
            case Wait::Blow:   return "no_blow_near";
            case Wait::Edge:   return "across_edge";
            default:           return "";
        }
    }

    Effect const* External::On(ObjectGuid target) const
    {
        for (Effect const& effect : Effects)
            if (effect.Target == target)
                return &effect;
        return nullptr;
    }

    // ---- Snapshot ---------------------------------------------------------------------------------------------------

    Agent const* Snapshot::FindAgent(ObjectGuid bot) const
    {
        for (Agent const& agent : Agents)
            if (agent.Bot == bot)
                return &agent;
        return nullptr;
    }

    Member const* Snapshot::FindMember(ObjectGuid guid) const
    {
        for (Member const& member : Members)
            if (member.Guid == guid)
                return &member;
        return nullptr;
    }

    // ---- Lane -------------------------------------------------------------------------------------------------------

    Order* Lane::Find(uint64 id)
    {
        Order* const order = _board.Find(id);
        return order && order->Kind == OrderKind::External ? order : nullptr;
    }

    uint64 Lane::Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, ObjectGuid target, std::string const& targetName,
        uint32 spell, uint32 nowMs)
    {
        for (Order& order : _board.Of(OrderKind::External))
        {
            if (order.Bot != bot || order.Spell != spell || order.Target != target || order.Why == Reason::Own || !IsUnfired(order.State))
                continue;
            order.External.FiredMs = nowMs;
            _board.SetState(order, OrderState::Fired, Reason::None, nowMs);
            if (order.External.OutcomeSeen)
                _board.SetState(order, OrderState::Landed, Reason::None, nowMs);
            return order.Id;
        }
        Order own;
        own.Kind = OrderKind::External;
        own.Party = party;
        own.Bot = bot;
        own.BotName = botName;
        own.Target = target;
        own.External.TargetName = targetName;
        own.Spell = spell;
        own.IssuedMs = nowMs;
        own.External.FiredMs = nowMs;
        Order& added = _board.Add(std::move(own));
        _board.SetState(added, OrderState::Fired, Reason::Own, nowMs);
        return added.Id;
    }

    void Lane::Outcome(ObjectGuid bot, uint32 spell, ObjectGuid target, uint32 nowMs)
    {
        Order* order = nullptr;
        for (Order& candidate : _board.Of(OrderKind::External))
            if (candidate.Bot == bot && candidate.Spell == spell && candidate.Target == target && OpenOrder(candidate)
                && candidate.State != OrderState::Issued && (!order || candidate.Id > order->Id))
                order = &candidate;
        if (!order)
            return;
        if (order->State == OrderState::Accepted)
        {
            // The aura applied inside the cast call: the fire that follows closes it as landed.
            order->External.OutcomeSeen = true;
            return;
        }
        _board.SetState(*order, OrderState::Landed, Reason::None, nowMs);
    }

    void Lane::Ask(ObjectGuid party, ObjectGuid target, ObjectGuid bot, uint32 nowMs)
    {
        for (AskRecord& ask : _state.Asks)
            if (ask.Target == target)
            {
                if (Diff(nowMs, ask.LastMs) > 2000)
                    ask.FirstMs = nowMs;
                ask.LastMs = nowMs;
                ask.Bot = bot;
                ask.Party = party;
                return;
            }
        _state.Asks.push_back({ party, target, bot, nowMs, nowMs });
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Need> const needs = FindNeeds(snapshot, *this, config);
        for (Order& order : _board.Of(OrderKind::External))
        {
            if (order.Why == Reason::Own)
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
                    _board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
                    continue;
                }
                if (Answered(*member, now))
                {
                    _board.SetState(order, OrderState::Cancelled, Reason::Covered, now);
                    continue;
                }
                bool const needed = std::any_of(needs.begin(), needs.end(), [&](Need const& need) { return need.Target == order.Target; });
                if (!needed)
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
            if (order.State == OrderState::Fired)
            {
                // The aura hook is the outcome; the standing aura of this bot's external on the target is the same fact.
                if (member && member->CoverCaster == order.Bot && member->CoverSpell == order.Spell && Covered(*member, now))
                    _board.SetState(order, OrderState::Landed, Reason::None, now);
                else if (Diff(now, order.External.FiredMs) > int64(config.OutcomeMs))
                    _board.SetState(order, OrderState::Missed, Reason::NoOutcome, now);
            }
        }
        _board.EraseIf([&](Order const& order)
        {
            return order.Kind == OrderKind::External && (!IsOpen(order.State) || order.Why == Reason::Own)
                && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
        std::erase_if(_state.Asks, [&](AskRecord const& ask) { return Diff(now, ask.LastMs) > 10000; });
    }

    void Lane::Commit(Snapshot const& snapshot, std::vector<Order> orders, std::vector<Need> needs)
    {
        _state.Needs = std::move(needs);
        _state.Parties = snapshot.Parties;
        for (Order& order : orders)
            _board.Issue(std::move(order), snapshot.NowMs);
    }

    Order const* Lane::AcceptedOrderOf(ObjectGuid bot) const
    {
        for (Order const& order : Orders())
            if (order.Bot == bot && order.Why != Reason::Own && order.State == OrderState::Accepted)
                return &order;
        return nullptr;
    }

    bool Lane::Planned(ObjectGuid party) const
    {
        return std::find(_state.Parties.begin(), _state.Parties.end(), party) != _state.Parties.end();
    }

    Order const* Lane::OpenOrderOn(ObjectGuid target, uint32 nowMs, uint32 inFlightMs) const
    {
        Order const* found = nullptr;
        for (Order const& order : Orders())
        {
            if (order.Target != target)
                continue;
            // An own cast is in flight until its outcome window passes (or its aura shows on the target).
            bool const open = order.Why == Reason::Own ? Diff(nowMs, order.External.FiredMs) <= int64(inFlightMs) : IsOpen(order.State);
            if (open && (!found || order.Id > found->Id))
                found = &order;
        }
        return found;
    }

    Need const* Lane::NeedOf(ObjectGuid target) const
    {
        for (Need const& need : _state.Needs)
            if (need.Target == target)
                return &need;
        return nullptr;
    }

    uint32 Lane::AskedMs(ObjectGuid target, uint32 nowMs, uint32 holdMs, ObjectGuid* by) const
    {
        for (AskRecord const& ask : _state.Asks)
            if (ask.Target == target && Diff(nowMs, ask.LastMs) <= int64(holdMs))
            {
                if (by)
                    *by = ask.Bot;
                return ask.LastMs ? ask.LastMs : 1;
            }
        return 0;
    }

    uint32 Lane::FirstAskMs(ObjectGuid target) const
    {
        for (AskRecord const& ask : _state.Asks)
            if (ask.Target == target)
                return ask.FirstMs;
        return 0;
    }

    // ---- Planner ----------------------------------------------------------------------------------------------------

    std::vector<RaidUse> PlanRaidTurns(std::vector<Agent> const& agents, std::vector<RaidTurn> turns, uint32 nowMs, uint32 leadMs)
    {
        struct Item { Agent const* Holder; External const* Spell; };
        std::vector<Item> items;
        for (Agent const& agent : agents)
            if (agent.Alive)
                for (External const& external : agent.Externals)
                    if (external.SchoolMask && external.RecoveryMs && !external.FullHeal)
                        items.push_back({ &agent, &external });
        std::stable_sort(turns.begin(), turns.end(), [](RaidTurn const& a, RaidTurn const& b) { return After(b.LandMs, a.LandMs); });
        std::stable_sort(items.begin(), items.end(), [](Item const& a, Item const& b) { return a.Spell->RecoveryMs < b.Spell->RecoveryMs; });

        // Who has nothing in a window, as the turns come: an external given to a member does not cover the healer's own need.
        std::vector<RaidTurn> const open = turns;
        std::vector<RaidUse> uses;
        for (Item const& item : items)
        {
            Agent const& agent = *item.Holder;
            External const& external = *item.Spell;
            auto const memberFor = [&](std::size_t i, bool guarded) -> RaidTurn::Open const*
            {
                RaidTurn const& turn = turns[i];
                if (!(external.SchoolMask & turn.SchoolMask))
                    return nullptr;
                if (external.Redirects && std::any_of(open[i].Members.begin(), open[i].Members.end(), [&](RaidTurn::Open const& member) { return member.Member == agent.Bot; }))
                    return nullptr;
                RaidTurn::Open const* best = nullptr;
                for (RaidTurn::Open const& member : turn.Members)
                {
                    if (member.Guarded != guarded || (member.Member == agent.Bot && !external.SelfOk))
                        continue;
                    if (!best || (external.Pacifies && best->Strikes && !member.Strikes))
                        best = &member;
                }
                return best;
            };
            // From the first window on: every use at least the cooldown from its others, none before the external is ready.
            std::vector<uint32> placed;
            for (bool const guarded : { false, true })
                for (std::size_t i = 0; i < turns.size(); ++i)
                {
                    uint32 const landMs = turns[i].LandMs;
                    if (!After(landMs, nowMs) || After(nowMs + external.ReadyInMs, After(landMs, nowMs + leadMs) ? landMs - leadMs : nowMs)
                        || std::any_of(placed.begin(), placed.end(), [&](uint32 other) { return std::abs(Diff(other, landMs)) < int64(external.RecoveryMs); }))
                        continue;
                    RaidTurn::Open const* const member = memberFor(i, guarded);
                    if (!member)
                        continue;
                    ObjectGuid const target = member->Member;
                    uses.push_back({ agent.Bot, external.Spell, target, landMs, external.RecoveryMs, landMs - RaidUseLeadMs });
                    std::erase_if(turns[i].Members, [&](RaidTurn::Open const& other) { return other.Member == target; });
                    placed.push_back(landMs);
                }
        }
        std::stable_sort(uses.begin(), uses.end(), [](RaidUse const& a, RaidUse const& b) { return After(b.FireMs, a.FireMs); });
        return uses;
    }

    bool GoesForTouches(RaidUse const& use, uint32 durationMs, uint32 nowMs)
    {
        return After(use.LandMs, nowMs) && Diff(use.LandMs, nowMs) + int64(TouchUseSpareMs) <= int64(durationMs);
    }

    std::map<ObjectGuid, uint32> OpenAtNext(std::vector<RaidTurn> const& turns, std::vector<RaidUse> const& uses)
    {
        std::map<ObjectGuid, uint32> open;
        auto const next = std::min_element(turns.begin(), turns.end(), [](RaidTurn const& a, RaidTurn const& b) { return After(b.LandMs, a.LandMs); });
        if (next == turns.end())
            return open;
        for (RaidTurn::Open const& member : next->Members)
            if (!member.Guarded && std::none_of(uses.begin(), uses.end(), [&](RaidUse const& use) { return use.Target == member.Member && use.LandMs == next->LandMs; }))
                open[member.Member] = next->LandMs;
        return open;
    }

    uint32 KeptForTurn(std::vector<RaidUse> const& uses, ObjectGuid bot, uint32 spell, uint32 nowMs)
    {
        for (RaidUse const& use : uses)
            if (use.Bot == bot && use.Spell == spell && After(use.LandMs, nowMs) && After(nowMs + use.RecoveryMs, use.FireMs))
                return use.LandMs;
        return 0;
    }

    std::vector<Need> FindNeeds(Snapshot const& snapshot, Lane const& lane, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Need> out;
        for (Member const& member : snapshot.Members)
        {
            if (!member.Alive || Answered(member, now))
                continue;
            Need const* const previous = lane.NeedOf(member.Guid);
            bool const asked = member.AskedMs != 0 || member.PlannedSpell;
            if (member.Deadly || asked)
            {
                Need need;
                need.Party = member.Party;
                need.Target = member.Guid;
                need.Kind = member.Deadly ? NeedKind::Deadly : NeedKind::Asked;
                bool const keep = previous && Diff(now, previous->LastMs) <= int64(config.NeedHoldMs);
                need.SinceMs = keep ? previous->SinceMs : now;
                need.LastMs = now;
                need.Told = keep ? previous->Told : Wait::None;
                out.push_back(need);
            }
            else if (previous && Diff(now, previous->LastMs) <= int64(config.NeedHoldMs))
                out.push_back(*previous);
        }
        return out;
    }

    bool CasterFalls(float healthPct, float lowestPct, float handedPct, float endPct, float floorPct)
    {
        // The redirect ends at `endPct` of its caster's health: it hands no more than that leaves, and the caster's own damage comes on top.
        return handedPct > 0.0f && lowestPct - std::min(handedPct, std::max(0.0f, healthPct - endPct)) < floorPct;
    }

    bool RedirectWaits(Member const& member, uint32 nowMs, Config const& config)
    {
        // Every tick on a drained member that comes before the redirect is lost to it.
        if (member.Drained)
            return false;
        // A fall that is still some way off is the heals' to answer: they land before it, and the caster keeps its health.
        if (member.Deadly && member.CrossMs && !member.Relief)
            return Diff(member.CrossMs, nowMs) > int64(config.RedirectFallMs);
        return member.HealthPct > config.RedirectHealthPct;
    }

    bool PressFells(float healthPct, float lowestPct, float handedPct, float endPct, float floorPct)
    {
        return handedPct > 0.0f && (lowestPct < floorPct || CasterFalls(healthPct, lowestPct, handedPct, endPct, floorPct));
    }

    Wait WaitsFor(Snapshot const& snapshot, Member const& member, Need const& need, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        if (member.PlannedSpell)
            return Wait::None;
        if (member.Drained && need.Kind == NeedKind::Deadly)
        {
            bool const group = std::find(snapshot.GroupOrdered.begin(), snapshot.GroupOrdered.end(), need.Party) != snapshot.GroupOrdered.end();
            bool const falls = member.CrossMs && Diff(member.CrossMs, now) <= int64(config.LateMs);
            if (!falls && Diff(now, need.SinceMs) < int64(config.WallGraceMs) && (member.OwnAnswers || group))
                return member.OwnAnswers ? Wait::Own : Wait::Group;
            return member.HealAnswers && member.CrossMs && Diff(member.CrossMs, now) > int64(config.HealLeadMs) ? Wait::Heal : Wait::None;
        }
        if (member.FirstHit && member.HealthPct >= config.FirstHitPct)
            return Wait::First;
        // The tank's wall row fires on the same projection.
        if (member.Tank && member.DeadlyAny && member.WallReady && Diff(now, need.SinceMs) < int64(config.WallGraceMs))
            return Wait::Own;
        if (need.Kind == NeedKind::Asked)
            return member.WallReady && member.HealthPct > config.AskedOwnPct ? Wait::Own : Wait::None;
        // With no time known for the fall the wait is counted from the need's start.
        int64 const leftMs = member.CrossMs ? Diff(member.CrossMs, now) : int64(config.LateMs) + int64(config.WallGraceMs) - Diff(now, need.SinceMs);
        if (leftMs <= int64(config.LateMs))
            return Wait::None;
        if (member.OwnAnswers)
            return Wait::Own;
        if (std::find(snapshot.GroupOrdered.begin(), snapshot.GroupOrdered.end(), need.Party) != snapshot.GroupOrdered.end())
            return Wait::Group;
        return member.HealAnswers && leftMs > int64(config.HealLeadMs) ? Wait::Heal : Wait::None;
    }

    std::vector<Order> PlanExternals(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Need>& needs)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<Order> out;
        std::vector<ObjectGuid> busy;   // bots holding an open order, this plan's included
        for (Order const& order : lane.Orders())
            if (OpenOrder(order))
                busy.push_back(order.Bot);

        // The deadly needs first, of them those an external answers, then the oldest.
        std::vector<Need*> ordered;
        for (Need& need : needs)
            ordered.push_back(&need);
        auto const answered = [&](Need const* need)
        {
            return std::any_of(snapshot.Agents.begin(), snapshot.Agents.end(), [&](Agent const& agent)
            {
                return std::any_of(agent.Externals.begin(), agent.Externals.end(), [&](External const& external)
                {
                    Effect const* const effect = external.ReadyInMs ? nullptr : external.On(need->Target);
                    return effect && effect->Answers;
                });
            });
        };
        auto const rank = [&](Need const* need)
        {
            Member const* const member = snapshot.FindMember(need->Target);
            return snapshot.FindAgent(need->Target) || (member && member->Tank);
        };
        std::stable_sort(ordered.begin(), ordered.end(), [&](Need const* a, Need const* b)
        {
            if (a->Kind != b->Kind)
                return a->Kind == NeedKind::Deadly;
            if (bool const first = answered(a); first != answered(b))
                return first;
            // A healer answers its own fall before that of another member that is no tank: with it falls everyone it heals.
            if (bool const first = rank(a); first != rank(b))
                return first;
            return After(b->SinceMs, a->SinceMs);
        });

        for (Need* const need : ordered)
        {
            need->NoCandidate = false;
            need->Why = Wait::None;
            Member const* const member = snapshot.FindMember(need->Target);
            if (!member)
                continue;
            if (lane.OpenOrderOn(need->Target, now, config.OutcomeMs))
                continue;
            // Kept open after it was last seen: nothing threatens the member now, and the time that passes is no reason to spend an external.
            if (need->LastMs != now)
                continue;
            need->Why = WaitsFor(snapshot, *member, *need, config);
            if (need->Why != Wait::None)
                continue;

            // Who failed this need (refused, expired, cancelled, missed) is asked again after `RetryMs`; the last failed order
            // is the one a new order replaces.
            std::vector<ObjectGuid> failed;
            uint64 replaces = 0;
            uint8 attempt = 0;
            for (Order const& order : lane.Orders())
                if (order.Target == need->Target && order.External.NeedSinceMs == need->SinceMs && order.Why != Reason::Own)
                {
                    if (Diff(now, order.StateMs) < int64(config.RetryMs))
                        failed.push_back(order.Bot);
                    if (order.Id > replaces)
                        replaces = order.Id;
                    ++attempt;
                }

            auto const fallsWithin = [&](uint32 ms) { return need->Kind == NeedKind::Asked ? member->HealthPct <= config.AskedOwnPct
                : member->CrossMs && Diff(member->CrossMs, now) <= int64(ms); };
            bool const drained = member->Drained && need->Kind == NeedKind::Deadly;
            bool const falls = drained || fallsWithin(config.LateMs);
            // A member that falls soon takes an external kept for a raid damage window too.
            bool const fallsSoon = fallsWithin(config.KeptLateMs);
            bool kept = false;
            struct Pick { Agent const* Agent; External const* External; uint32 LastOrderedMs; bool Answers; };
            std::vector<Pick> picks;
            bool casterFalls = false;
            bool noBlow = false;
            bool occupied = false;
            bool across = false;
            for (Agent const& agent : snapshot.Agents)
            {
                if (agent.Party != need->Party || !agent.Alive || !agent.CanAct)
                    continue;
                across |= std::find(agent.Across.begin(), agent.Across.end(), need->Target) != agent.Across.end();
                if (std::find(failed.begin(), failed.end(), agent.Bot) != failed.end()
                    || std::find(agent.InReach.begin(), agent.InReach.end(), need->Target) == agent.InReach.end())
                    continue;
                // One that finishes another order first still has its external for the member; one that falls now does not wait for that.
                if (std::find(busy.begin(), busy.end(), agent.Bot) != busy.end()
                    || (!falls && BotOrder::BusyForOtherKind(lane.Board(), agent.Bot, OrderKind::External)))
                {
                    occupied |= std::any_of(agent.Externals.begin(), agent.Externals.end(), [&](External const& external)
                        { return !external.ReadyInMs && (external.SelfOk || agent.Bot != need->Target) && (external.TankOk || !member->Tank); });
                    continue;
                }
                External const* best = nullptr;
                bool bestAnswers = false;
                for (External const& external : agent.Externals)
                {
                    if (external.ReadyInMs || (!external.SelfOk && agent.Bot == need->Target) || (!external.TankOk && member->Tank)
                        || std::find(external.Barred.begin(), external.Barred.end(), need->Target) != external.Barred.end())
                        continue;
                    bool const planned = member->PlannedSpell == external.Spell && member->PlannedBot == agent.Bot;
                    if (external.KeptForMs && !planned && !fallsSoon && (!drained || external.KeptForGuard))
                    {
                        kept = true;
                        continue;
                    }
                    Effect const* const effect = external.On(need->Target);
                    bool const answers = planned || (effect && effect->Answers);
                    // What it does is not weighed for a member that nothing the timeline names kills: its health alone decides.
                    if (external.FullHeal && ((effect && !answers) || member->HealthPct > config.FullHealPct))
                        continue;
                    // One that takes nothing off the hit (a school it does not cover) is kept.
                    if (effect && !answers && effect->AfterPct <= member->ProjectedPct + 1.0f)
                        continue;
                    // The caster meets its own hit first, whatever its external was planned or asked for.
                    if ((external.Redirects && (drained ? agent.Dies : agent.Falls)) || (effect && (drained ? effect->CasterDies : effect->CasterFalls)))
                    {
                        casterFalls = true;
                        continue;
                    }
                    // Nor does it give the heal it needs itself away, but to the tank.
                    if (external.FullHeal && external.SelfOk && agent.Bot != need->Target && !member->Tank && agent.Falls)
                    {
                        casterFalls = true;
                        continue;
                    }
                    if (external.Redirects && !planned && RedirectWaits(*member, now, config))
                    {
                        noBlow = true;
                        continue;
                    }
                    if (!best || (answers != bestAnswers ? answers : external.RecoveryMs < best->RecoveryMs))
                    {
                        best = &external;
                        bestAnswers = answers;
                    }
                }
                if (!best)
                    continue;
                uint32 last = 0;
                for (Order const& order : lane.Orders())
                    if (order.Bot == agent.Bot && order.Why != Reason::Own && (!last || After(order.IssuedMs, last)))
                        last = order.IssuedMs;
                picks.push_back({ &agent, best, last, bestAnswers });
            }
            if (picks.empty())
            {
                need->NoCandidate = !casterFalls && !kept && !noBlow && !across && (!occupied || falls);
                need->Why = casterFalls ? Wait::Caster : noBlow ? Wait::Blow : kept ? Wait::Kept : occupied ? Wait::Busy : across ? Wait::Edge : Wait::None;
                continue;
            }
            std::sort(picks.begin(), picks.end(), [&](Pick const& a, Pick const& b)
            {
                bool const aPlanned = !need->Planned.IsEmpty() && a.Agent->Bot == need->Planned;
                bool const bPlanned = !need->Planned.IsEmpty() && b.Agent->Bot == need->Planned;
                if (aPlanned != bPlanned)
                    return aPlanned;
                if (a.Answers != b.Answers)
                    return a.Answers;
                if (a.External->RecoveryMs != b.External->RecoveryMs)
                    return a.External->RecoveryMs < b.External->RecoveryMs;
                if (a.LastOrderedMs != b.LastOrderedMs)
                    return !a.LastOrderedMs || (b.LastOrderedMs && After(b.LastOrderedMs, a.LastOrderedMs));
                return a.Agent->Name < b.Agent->Name;
            });
            Pick const& pick = picks.front();
            Order order;
            order.Kind = OrderKind::External;
            order.Party = need->Party;
            order.Bot = pick.Agent->Bot;
            order.BotName = pick.Agent->Name;
            order.Target = member->Guid;
            order.External.TargetName = member->Name;
            order.Spell = pick.External->Spell;
            order.External.Need = need->Kind;
            order.External.NeedSinceMs = need->SinceMs;
            order.External.ProjectedPct = member->ProjectedPct;
            order.External.RecoveryMs = pick.External->RecoveryMs;
            order.Attempt = attempt;
            order.Replaces = replaces;
            order.External.Candidates = uint32(picks.size());
            order.External.DriverSpell = need->Kind == NeedKind::Deadly ? member->DriverSpell : 0;
            order.External.CrossMs = member->CrossMs;
            order.External.Answers = pick.Answers;
            order.External.Waited = WaitName(need->Told);
            busy.push_back(order.Bot);
            out.push_back(std::move(order));
        }
        return out;
    }
}
