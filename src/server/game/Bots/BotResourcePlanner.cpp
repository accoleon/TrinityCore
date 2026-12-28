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

#include "BotResourcePlanner.h"
#include "BotDefensiveValue.h"
#include <tuple>
#include <algorithm>
#include <optional>
#include <cstdlib>
#include <iterator>
#include <set>

namespace BotBattleResPlan
{
    namespace
    {
        uint8 TargetRank(MemberRole role)
        {
            switch (role)
            {
                case MemberRole::Tank:   return 0;
                case MemberRole::Healer: return 1;
                default:                 return 2;
            }
        }

        uint32 RaiserRank(Agent const& agent)
        {
            using BotBattleResRules::Role;
            return BotBattleResRules::RaiserRank(agent.Role == MemberRole::Tank ? Role::Tank : agent.Role == MemberRole::Healer ? Role::Healer
                : Role::Damage, agent.CastMs);
        }

        bool IsBattleRes(Order const& order) { return order.Kind == OrderKind::BattleRes; }

        /// The raiser's cast ended before it was done: no request came of it.
        bool CutShort(Snapshot const& snapshot, Order const& order)
        {
            Agent const* const raiser = snapshot.FindAgent(order.Bot);
            BotBattleResPlan::Dead const* const dead = snapshot.FindDead(order.Target);
            return raiser && raiser->CastMs && dead
                && BotBattleResRules::Interrupted(raiser->Casting, dead->Requested, false, uint32(std::max<int64>(0, Diff(snapshot.NowMs, order.Res.FiredMs))));
        }
    }

    Agent const* Snapshot::FindAgent(ObjectGuid bot) const
    {
        for (Agent const& agent : Agents)
            if (agent.Bot == bot)
                return &agent;
        return nullptr;
    }

    BotBattleResPlan::Dead const* Snapshot::FindDead(ObjectGuid guid) const
    {
        for (BotBattleResPlan::Dead const& dead : Dead)
            if (dead.Guid == guid)
                return &dead;
        return nullptr;
    }

    bool Snapshot::IsLiving(ObjectGuid guid) const
    {
        return std::find(Living.begin(), Living.end(), guid) != Living.end();
    }

    Order* Lane::Find(uint64 id)
    {
        Order* const order = _board.Find(id);
        return order && IsBattleRes(*order) ? order : nullptr;
    }

    uint64 Lane::Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, ObjectGuid target, std::string const& targetName,
        uint32 spell, uint32 nowMs)
    {
        for (Order const& order : Orders())
            if (order.Bot == bot && order.Target == target && order.Why != Reason::Own && IsUnfired(order.State))
            {
                Order* const open = _board.Find(order.Id);
                open->Res.FiredMs = nowMs;
                _board.SetState(*open, OrderState::Fired, Reason::None, nowMs);
                return open->Id;
            }
        Order own;
        own.Kind = OrderKind::BattleRes;
        own.Bot = bot;
        own.BotName = botName;
        own.Party = party;
        own.Target = target;
        own.Spell = spell;
        own.IssuedMs = nowMs;
        own.Res.TargetName = targetName;
        own.Res.FiredMs = nowMs;
        Order& added = _board.Add(std::move(own));
        _board.SetState(added, OrderState::Fired, Reason::Own, nowMs);
        return added.Id;
    }

    void Lane::Outcome(ObjectGuid raiser, ObjectGuid target, bool accepted, uint32 nowMs)
    {
        for (Order const& order : Orders())
        {
            if (order.Bot != raiser || order.Target != target || !IsOpen(order.State))
                continue;
            Order* const open = _board.Find(order.Id);
            if (accepted)
                _board.SetState(*open, OrderState::Landed, open->Why == Reason::Own ? Reason::Own : Reason::None, nowMs);
            else
                _board.SetState(*open, OrderState::Missed, Reason::NoCharge, nowMs);
            return;
        }
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        for (ObjectGuid const& living : snapshot.Living)
        {
            _state.DeadSince.erase(living);
            _state.RequestedMs.erase(living);
            _state.RunBackSec.erase(living);
            _state.Calls.erase(living);
            std::erase_if(_state.HeldLogged, [&](std::pair<ObjectGuid, uint32> const& held) { return held.first == living; });
        }
        for (BotBattleResPlan::Dead const& dead : snapshot.Dead)
            _state.DeadSince.try_emplace(dead.Guid, dead.DiedMs ? dead.DiedMs : now);

        for (Order const& view : Orders())
        {
            Order& order = *_board.Find(view.Id);
            bool const own = order.Why == Reason::Own;
            if (order.State == OrderState::Fired)
            {
                if (snapshot.IsLiving(order.Target))
                    _board.SetState(order, OrderState::Landed, own ? Reason::Own : Reason::None, now);
                else if (Diff(now, order.Res.FiredMs) > int64(config.OutcomeMs) || CutShort(snapshot, order))
                    _board.SetState(order, OrderState::Missed, Reason::NoOutcome, now);
                continue;
            }
            if (own || !IsUnfired(order.State))
                continue;
            Agent const* const agent = snapshot.FindAgent(order.Bot);
            BotBattleResPlan::Dead const* const dead = snapshot.FindDead(order.Target);
            if (order.State == OrderState::Issued && Diff(now, order.StateMs) > int64(config.AckTimeoutMs))
                _board.SetState(order, OrderState::Refused, Reason::Unknown, now);
            else if (!snapshot.Encounter)
                _board.SetState(order, OrderState::Cancelled, Reason::WindowClosed, now);
            else if (!agent || !agent->Alive)
                _board.SetState(order, OrderState::Refused, Reason::Dead, now);
            else if (snapshot.IsLiving(order.Target))
                _board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
            else if (agent->KeepsForm)
                _board.SetState(order, OrderState::Cancelled, Reason::Busy, now);
            else if (!dead)
                _board.SetState(order, OrderState::Cancelled, Reason::TargetGone, now);
            else if (dead->Call == BotBattleResRules::Call::Lost)
                _board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
        }

        _board.EraseIf([&](Order const& order)
        {
            return IsBattleRes(order) && !IsOpen(order.State) && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
    }

    void Lane::Commit(Snapshot const& snapshot, std::vector<Order> orders)
    {
        for (Order& order : orders)
            _board.Issue(std::move(order), snapshot.NowMs);
        _state.Parties = snapshot.Parties;
    }

    uint32 Lane::InFlight(Snapshot const& snapshot) const
    {
        uint32 held = 0;
        for (Order const& order : Orders())
            if (IsOpen(order.State))
                ++held;
        for (BotBattleResPlan::Dead const& dead : snapshot.Dead)
            if (dead.Requested && !OpenOrderOn(dead.Guid))
                ++held;
        return held;
    }

    Order const* Lane::AcceptedOrderOf(ObjectGuid bot) const
    {
        for (Order const& order : Orders())
            if (order.Bot == bot && order.Why != Reason::Own && order.State == OrderState::Accepted)
                return &order;
        return nullptr;
    }

    Order const* Lane::OpenOrderOn(ObjectGuid target) const
    {
        for (Order const& order : Orders())
            if (order.Target == target && IsOpen(order.State))
                return &order;
        return nullptr;
    }

    bool Lane::Planned(ObjectGuid party) const
    {
        return std::find(_state.Parties.begin(), _state.Parties.end(), party) != _state.Parties.end();
    }

    std::vector<Order> PlanBattleRes(Snapshot const& snapshot, Lane const& lane, Config const& /*config*/, std::vector<Held>& held)
    {
        std::vector<Order> out;
        if (!snapshot.Encounter)
            return out;

        uint32 const inFlight = lane.InFlight(snapshot);
        uint32 available = snapshot.Charges > inFlight ? snapshot.Charges - inFlight : 0;

        std::vector<BotBattleResPlan::Dead const*> needs;
        for (BotBattleResPlan::Dead const& dead : snapshot.Dead)
            if (dead.Needed && !dead.Requested && !lane.OpenOrderOn(dead.Guid))
                needs.push_back(&dead);
        std::sort(needs.begin(), needs.end(), [](BotBattleResPlan::Dead const* a, BotBattleResPlan::Dead const* b)
        {
            if (TargetRank(a->Role) != TargetRank(b->Role))
                return TargetRank(a->Role) < TargetRank(b->Role);
            if (a->DiedMs != b->DiedMs)
                return Diff(a->DiedMs, b->DiedMs) < 0;
            return a->Guid < b->Guid;
        });

        std::set<ObjectGuid> busy;
        for (Order const& order : lane.Orders())
            if (IsOpen(order.State))
                busy.insert(order.Bot);

        for (BotBattleResPlan::Dead const* need : needs)
        {
            auto const hold = [&](Reason why)
            {
                held.push_back({ need->Guid, need->Name, need->Party, need->Role, need->DiedMs, why, need->Call });
            };
            if (available && need->Call != BotBattleResRules::Call::Raise)
            {
                hold(Reason::None);
                continue;
            }
            if (!available)
            {
                hold(Reason::NoCharge);
                continue;
            }

            // The bots that failed this need (this death) before, and the last of their orders.
            std::set<ObjectGuid> failed;
            uint8 attempt = 0;
            uint64 replaces = 0;
            for (Order const& order : lane.Orders())
                if (order.Target == need->Guid && order.Why != Reason::Own && order.Res.DiedMs == need->DiedMs
                    && (IsFailed(order.State) || order.State == OrderState::Cancelled))
                {
                    // A cast cut short leaves its raiser free to cast again; the third time another one is asked. One that kept its form
                    // is asked again once nothing attacks it.
                    bool const keptForm = order.State == OrderState::Cancelled && order.Why == Reason::Busy;
                    // What kept a raiser from its cast (a heal under way, a short refusal of the corpse) passes: it is asked again.
                    bool const passed = BotOrder::Diff(snapshot.NowMs, order.StateMs) >= int64(BotBattleResRules::RAISER_AGAIN_MS);
                    if (!keptForm && !passed && (order.State != OrderState::Missed || order.Why != Reason::NoOutcome || attempt >= 2))
                        failed.insert(order.Bot);
                    ++attempt;
                    replaces = order.Id;
                }

            std::vector<Agent const*> candidates;
            // What keeps the raiser that is nearest to casting from it.
            constexpr Reason NEAREST[] = { Reason::Hazard, Reason::Range, Reason::Busy, Reason::Stunned, Reason::Cooldown, Reason::NotKnown };
            std::size_t nearest = std::size(NEAREST) - 1;
            for (Agent const& agent : snapshot.Agents)
            {
                if (!agent.Alive || !agent.Spell)
                    continue;
                bool const reaches = std::find(agent.InReach.begin(), agent.InReach.end(), need->Guid) != agent.InReach.end();
                Reason const keeps = agent.ReadyInMs ? Reason::Cooldown : !agent.CanAct ? Reason::Stunned
                    : agent.KeepsForm || busy.count(agent.Bot) || BotOrder::BusyForOtherKind(lane.Board(), agent.Bot, OrderKind::BattleRes) ? Reason::Busy
                    : !reaches ? Reason::Range : failed.count(agent.Bot) ? Reason::Busy
                    : agent.InHazard ? Reason::Hazard : Reason::None;
                if (keeps == Reason::None)
                    candidates.push_back(&agent);
                else
                    nearest = std::min(nearest, std::size_t(std::find(std::begin(NEAREST), std::end(NEAREST), keeps) - std::begin(NEAREST)));
            }
            if (candidates.empty())
            {
                hold(NEAREST[nearest]);
                continue;
            }
            std::sort(candidates.begin(), candidates.end(), [&](Agent const* a, Agent const* b)
            {
                if (RaiserRank(*a) != RaiserRank(*b))
                    return RaiserRank(*a) < RaiserRank(*b);
                bool const sameA = a->Party == need->Party, sameB = b->Party == need->Party;
                if (sameA != sameB)
                    return sameA;
                return a->Bot < b->Bot;
            });
            Agent const& raiser = *candidates.front();

            Order order;
            order.Kind = OrderKind::BattleRes;
            order.Bot = raiser.Bot;
            order.BotName = raiser.Name;
            order.Party = need->Party;
            order.Target = need->Guid;
            order.Spell = raiser.Spell;
            order.Attempt = attempt;
            order.Replaces = replaces;
            order.Res.TargetName = need->Name;
            order.Res.TargetRole = need->Role;
            order.Res.RaiserRole = raiser.Role;
            order.Res.DiedMs = need->DiedMs;
            order.Res.Charges = snapshot.Charges;
            order.Res.InFlight = inFlight + uint32(out.size());
            order.Res.Candidates = uint32(candidates.size());
            order.Res.Dead = uint32(snapshot.Dead.size());
            out.push_back(std::move(order));
            busy.insert(raiser.Bot);
            --available;
        }
        return out;
    }
}

namespace BotDefensivePlan
{
    namespace
    {
        bool IsDefensive(Order const& order) { return order.Kind == OrderKind::Defensive; }

        bool SameHit(Need const& need, ObjectGuid member, Hit const& hit, uint32 sameHitMs)
        {
            return need.Member == member && need.Caster == hit.Caster && need.Spell == hit.Spell
                && std::abs(Diff(need.LandMs, hit.LandMs)) <= int64(sameHitMs);
        }
    }

    Member const* Snapshot::FindMember(ObjectGuid guid) const
    {
        for (Member const& member : Members)
            if (member.Guid == guid)
                return &member;
        return nullptr;
    }

    Order* Lane::Find(uint64 id)
    {
        Order* const order = _board.Find(id);
        return order && IsDefensive(*order) ? order : nullptr;
    }

    uint64 Lane::Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, uint32 spell, bool standing, uint32 nowMs, Protection const& cast)
    {
        for (Order const& view : Orders())
            if (view.Bot == bot && view.Why != Reason::Own && IsUnfired(view.State))
            {
                float projectedPct = view.Defense.ProjectedPct;
                for (Need const& need : _state.Needs)
                    if (need.Order == view.Id)
                        projectedPct = std::min(projectedPct, need.ProjectedPct);
                if (!Closes(view, spell, TakenOff(cast.HealthPct, projectedPct, cast.WorthPct, cast.Share), projectedPct, cast.FloorPct))
                    continue;
                Order& order = *_board.Find(view.Id);
                order.Defense.FiredMs = nowMs;
                if (order.Spell != spell)
                    order.Spell = spell;
                _board.SetState(order, OrderState::Fired, Reason::None, nowMs);
                if (standing)
                    _board.SetState(order, OrderState::Landed, Reason::None, nowMs);
                return order.Id;
            }
        Order own;
        own.Kind = OrderKind::Defensive;
        own.Bot = bot;
        own.BotName = botName;
        own.Party = party;
        own.Target = bot;
        own.Spell = spell;
        own.IssuedMs = nowMs;
        own.Defense.FiredMs = nowMs;
        Order& added = _board.Add(std::move(own));
        _board.SetState(added, standing ? OrderState::Landed : OrderState::Fired, Reason::Own, nowMs);
        return added.Id;
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;

        // The needs: each predicted hit, kept from its first prediction to the end of its watch.
        for (Member const& member : snapshot.Members)
            for (Hit const& hit : member.Hits)
            {
                Need* found = nullptr;
                for (Need& need : _state.Needs)
                    if (SameHit(need, member.Guid, hit, config.SameHitMs) && !After(now, need.LandMs))
                    {
                        found = &need;
                        break;
                    }
                if (!found)
                {
                    Need need;
                    need.Party = member.Party;
                    need.Member = member.Guid;
                    need.Name = member.Name;
                    need.Caster = hit.Caster;
                    need.Spell = hit.Spell;
                    need.FirstMs = now;
                    need.LowestPct = member.HealthPct;
                    _state.Needs.push_back(std::move(need));
                    found = &_state.Needs.back();
                }
                found->LastMs = now;
                found->LandMs = hit.LandMs;
                found->ProjectedPct = hit.ProjectedPct;
                found->ThroughCover = hit.ThroughCover;
                found->ThroughOwn = hit.ThroughOwn;
                if (hit.Planned)
                {
                    found->Planned = hit.Planned;
                    found->PlannedLeadMs = hit.PlannedLeadMs;
                }
            }
        for (Need& need : _state.Needs)
        {
            Member const* const member = snapshot.FindMember(need.Member);
            if (!member || After(now, need.LandMs + config.WatchMs))
                continue;
            if (!After(now, need.LandMs))
                need.CoveredUntilMs = member->CoveredUntilMs;
            if (!member->Alive)
            {
                need.Died = true;
                need.LowestPct = 0.0f;
            }
            else
                need.LowestPct = std::min(need.LowestPct, member->HealthPct);
        }

        for (Order const& view : Orders())
        {
            Order& order = *_board.Find(view.Id);
            Need const* need = nullptr;
            for (Need const& candidate : _state.Needs)
                if (candidate.Order == order.Id)
                    need = &candidate;
            if (need)
            {
                order.Defense.LowestPct = need->LowestPct;
                order.Defense.Died = need->Died;
                // A later prediction moved the hit: the fire time keeps its lead on it.
                if (IsUnfired(order.State) && need->LandMs != order.Defense.LandMs)
                {
                    uint32 const lead = order.Defense.LandMs - order.Defense.FireAtMs;
                    order.Defense.LandMs = need->LandMs;
                    order.Defense.DeadlineMs = need->LandMs;
                    order.Defense.FireAtMs = need->LandMs - lead;
                }
            }
            Member const* const member = snapshot.FindMember(order.Bot);
            bool const own = order.Why == Reason::Own;
            if (order.State == OrderState::Fired)
            {
                bool standing = false;
                if (member)
                    for (Defensive const& defensive : member->Defensives)
                        if (defensive.Spell == order.Spell && defensive.StandsUntilMs)
                            standing = true;
                if (standing)
                    _board.SetState(order, OrderState::Landed, own ? Reason::Own : Reason::None, now);
                else if (Diff(now, order.Defense.FiredMs) > int64(config.OutcomeMs))
                    _board.SetState(order, OrderState::Missed, Reason::NoOutcome, now);
                continue;
            }
            if (own || !IsUnfired(order.State))
                continue;
            if (order.State == OrderState::Issued && Diff(now, order.StateMs) > int64(config.AckTimeoutMs))
                _board.SetState(order, OrderState::Refused, Reason::Unknown, now);
            else if (!member || !member->Alive)
                _board.SetState(order, OrderState::Refused, Reason::Dead, now);
            else if (After(now, order.Defense.DeadlineMs + config.MinLeadMs))
                _board.SetState(order, OrderState::Expired, Reason::Deadline, now);
            else if (member->CoveredUntilMs && !(need && need->ThroughCover) && !After(order.Defense.LandMs, member->CoveredUntilMs)
                && After(order.Defense.FireAtMs, now))
                _board.SetState(order, OrderState::Cancelled, Reason::Covered, now);
            else if (need && Diff(now, need->LastMs) > int64(config.NeedHoldMs) && After(need->LandMs, now))
                _board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
        }

        std::erase_if(_state.Needs, [&](Need const& need)
        {
            return need.Reported && Diff(now, need.LandMs) > int64(config.WatchMs + config.KeepMs);
        });
        _board.EraseIf([&](Order const& order)
        {
            return IsDefensive(order) && !IsOpen(order.State) && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
    }

    void Lane::Commit(Snapshot const& snapshot, std::vector<Order> orders)
    {
        for (Order& order : orders)
        {
            Order const& issued = _board.Issue(std::move(order), snapshot.NowMs);
            for (Need& need : _state.Needs)
                if (need.Member == issued.Bot && need.Caster == issued.Defense.Caster && need.Spell == issued.Defense.DriverSpell
                    && need.LandMs == issued.Defense.LandMs)
                {
                    need.Order = issued.Id;
                    ++need.Orders;
                    break;
                }
        }
        _state.Parties = snapshot.Parties;
    }

    Order const* Lane::AcceptedOrderOf(ObjectGuid bot) const
    {
        for (Order const& order : Orders())
            if (order.Bot == bot && order.Why != Reason::Own && order.State == OrderState::Accepted)
                return &order;
        return nullptr;
    }

    bool Lane::Holds(ObjectGuid bot, uint32 nowMs) const
    {
        for (Order const& order : Orders())
        {
            if (order.Bot != bot || order.Why == Reason::Own)
                continue;
            if (IsUnfired(order.State))
                return true;
            if ((order.State == OrderState::Fired || order.State == OrderState::Landed) && After(order.Defense.LandMs + 1000, nowMs))
                return true;
        }
        return false;
    }

    bool Lane::Planned(ObjectGuid party) const
    {
        return std::find(_state.Parties.begin(), _state.Parties.end(), party) != _state.Parties.end();
    }

    namespace
    {
        constexpr uint32 UsualLeadMs = 1500;
        constexpr uint32 MostLeadMs = 5000;
        constexpr uint32 StandsPastHitMs = 3000;

        /// The earliest the \a defensive, back \a backMs from now, is fired for a raid window landing \a landsMs from now; nullopt when it is not
        /// back in time.
        std::optional<int64> EarliestFireMs(Defensive const& defensive, int64 backMs, int64 landsMs, uint32 leadMs)
        {
            int64 const most = std::max<int64>({ leadMs, UsualLeadMs, std::min<int64>(MostLeadMs, int64(defensive.DurationMs) - StandsPastHitMs) });
            int64 const fire = std::max(backMs, landsMs - most);
            if (fire > std::max<int64>(0, landsMs - int64(leadMs)))
                return std::nullopt;
            return fire;
        }

        /// What a defensive on \a window is worth beside its others: one with a shield on every member half of another, a raid cooldown there
        /// breaks a tie, then the pull's first, then one past the fight's projected end.
        int32 WorthOf(BurstWindow const& window)
        {
            return window.PastEnd ? 1 : window.First ? 32 : window.Shielded ? 4096 : window.Served ? 8192 : 8256;
        }

        /// The windows of \a raid (in time order) the \a defensive answers, as bits: those worth the most together (`WorthOf`), and of those the
        /// ones it is back from soonest.
        uint64 RaidTurnsOf(std::vector<BurstWindow> const& raid, Defensive const& defensive, uint32 nowMs, uint32 leadMs)
        {
            struct Way { int32 Worth = 0; int64 BackMs = 0; uint64 Turns = 0; };
            std::vector<Way> ways = { { 0, defensive.ReadyInMs, 0 } };
            for (std::size_t i = 0; i < raid.size() && i < 64; ++i)
            {
                std::vector<Way> longer;
                for (Way const& way : ways)
                    if (std::optional<int64> const fire = EarliestFireMs(defensive, way.BackMs, Diff(raid[i].StartMs, nowMs), leadMs))
                        longer.push_back({ way.Worth + WorthOf(raid[i]), *fire + defensive.RecoveryMs, way.Turns | uint64(1) << i });
                for (Way const& way : longer)
                    if (std::none_of(ways.begin(), ways.end(), [&](Way const& other) { return other.Worth >= way.Worth && other.BackMs <= way.BackMs; }))
                    {
                        std::erase_if(ways, [&](Way const& other) { return other.Worth <= way.Worth && other.BackMs >= way.BackMs; });
                        ways.push_back(way);
                    }
            }
            return std::max_element(ways.begin(), ways.end(), [](Way const& a, Way const& b) { return a.Worth < b.Worth; })->Turns;
        }

        /// Sets when each of the \a defensive's uses \a turns (raid windows, in time order) is fired: as near the usual lead as its cooldown
        /// from the one before lets it, early enough that it is back for the next one.
        void SetFireTimes(std::vector<FightUse*> const& turns, Defensive const& defensive, uint32 nowMs, uint32 leadMs)
        {
            int64 const usual = std::max(leadMs, UsualLeadMs);
            std::vector<int64> fire(turns.size(), 0);       // from now
            int64 back = defensive.ReadyInMs;
            for (std::size_t i = 0; i < turns.size(); ++i)
            {
                fire[i] = EarliestFireMs(defensive, back, Diff(turns[i]->StartMs, nowMs), leadMs).value_or(back);
                back = fire[i] + defensive.RecoveryMs;
            }
            for (std::size_t i = turns.size(); i--;)
            {
                int64 const lands = Diff(turns[i]->StartMs, nowMs);
                int64 latest = lands - usual;
                if (i + 1 < turns.size())
                    latest = std::min<int64>(latest, fire[i + 1] - defensive.RecoveryMs);
                fire[i] = std::max(fire[i], latest);
                turns[i]->LeadMs = uint32(std::max<int64>(0, lands - fire[i]));
                turns[i]->AtMs = uint32(int64(turns[i]->StartMs) + usual - turns[i]->LeadMs);
            }
        }
    }

    namespace
    {
        /// Whether the \a defensive has a charge for each of its uses at \a fireInMs (from now).
        bool ChargesLast(Defensive const& defensive, std::vector<int64> fireInMs)
        {
            std::ranges::sort(fireInMs);
            uint32 charges = defensive.ReadyInMs ? 0 : defensive.AgainInMs ? 1 : defensive.Charges;
            int64 back = defensive.ReadyInMs ? defensive.ReadyInMs : defensive.AgainInMs;
            for (int64 const at : fireInMs)
            {
                for (; charges < defensive.Charges && back <= at; back += defensive.RecoveryMs)
                    ++charges;
                if (!charges)
                    return false;
                if (charges-- == defensive.Charges)
                    back = at + defensive.RecoveryMs;
            }
            return true;
        }
    }

    std::vector<FightUse> PlanFight(std::vector<BurstWindow> windows, std::vector<Defensive> const& defensives, uint32 nowMs, uint32 leadMs,
        std::vector<BurstWindow> raid, bool form, uint32 firstMs)
    {
        auto const past = [&](BurstWindow const& window)
        {
            return !After(window.StartMs, nowMs) || std::any_of(defensives.begin(), defensives.end(), [&](Defensive const& defensive)
            {
                return defensive.StandsUntilMs && !After(window.StartMs, defensive.StandsUntilMs);
            });
        };
        std::erase_if(windows, past);
        std::erase_if(raid, [&](BurstWindow const& window)
        {
            return !After(window.StartMs, nowMs) || std::any_of(defensives.begin(), defensives.end(), [&](Defensive const& defensive)
                { return !defensive.MoreHealth && defensive.StandsUntilMs && !After(window.StartMs, defensive.StandsUntilMs); });
        });
        std::vector<FightUse> uses;
        auto const fits = [&](Defensive const& defensive, BurstWindow const& window)
        {
            if (std::any_of(uses.begin(), uses.end(), [&](FightUse const& use)
                {
                    return use.StartMs == window.StartMs
                        || (use.Spell == defensive.Spell && !use.PastEnd && std::abs(Diff(use.AtMs, window.StartMs)) < int64(defensive.RecoveryMs));
                }))
                return false;
            return !After(nowMs + defensive.ReadyInMs, After(window.StartMs, nowMs + leadMs) ? window.StartMs - leadMs : nowMs);
        };
        auto const placeRaid = [&](Defensive const& defensive, std::vector<BurstWindow> open)
        {
            std::erase_if(open, [&](BurstWindow const& window)
                { return std::any_of(uses.begin(), uses.end(), [&](FightUse const& use) { return use.StartMs == window.StartMs; }); });
            // A use fired up to the longest lead early is back for a window a little closer than its cooldown.
            std::erase_if(open, [&](BurstWindow const& window)
            {
                return window.Spared && std::any_of(raid.begin(), raid.end(), [&](BurstWindow const& later)
                    { return !later.PastEnd && After(later.StartMs, window.StartMs) && Diff(later.StartMs, window.StartMs) + MostLeadMs < int64(defensive.RecoveryMs); });
            });
            Defensive next = defensive;
            for (FightUse const& use : uses)
                if (use.Spell == defensive.Spell)
                    next.ReadyInMs = uint32(std::max<int64>(next.ReadyInMs, Diff(use.StartMs, nowMs) - use.LeadMs + use.RecoveryMs));
            uint64 const chosen = RaidTurnsOf(open, next, nowMs, leadMs);
            std::vector<FightUse> placed;
            for (std::size_t i = 0; i < open.size() && i < 64; ++i)
                if (chosen >> i & 1)
                    placed.push_back({ .Spell = defensive.Spell, .StartMs = open[i].StartMs, .RecoveryMs = defensive.RecoveryMs, .PastEnd = open[i].PastEnd });
            std::vector<FightUse*> turns;
            for (FightUse& use : placed)
                turns.push_back(&use);
            SetFireTimes(turns, next, nowMs, leadMs);
            uses.insert(uses.end(), placed.begin(), placed.end());
            return !placed.empty();
        };
        std::vector<Defensive> order = defensives;
        std::erase_if(order, [](Defensive const& defensive) { return !defensive.RecoveryMs; });

        std::stable_sort(raid.begin(), raid.end(), [](BurstWindow const& a, BurstWindow const& b) { return After(b.StartMs, a.StartMs); });
        std::stable_sort(order.begin(), order.end(), [](Defensive const& a, Defensive const& b)
            { return a.MoreHealth != b.MoreHealth ? b.MoreHealth : a.RecoveryMs > b.RecoveryMs; });
        std::erase_if(raid, [&](BurstWindow const& window)
        {
            if (!form || !firstMs || window.StartMs != firstMs)
                return false;
            for (auto defensive = order.rbegin(); defensive != order.rend(); ++defensive)
                if (defensive->Share > 0.0f && !defensive->MoreHealth && placeRaid(*defensive, { window }))
                    return true;
            return false;
        });
        bool placed = false;
        for (Defensive const& defensive : order)
            if (defensive.Share > 0.0f && !(form && placed))
            {
                placed = true;
                placeRaid(defensive, raid);
            }

        std::stable_sort(windows.begin(), windows.end(), [](BurstWindow const& a, BurstWindow const& b) { return After(b.StartMs, a.StartMs); });
        std::stable_sort(order.begin(), order.end(), [](Defensive const& a, Defensive const& b)
        {
            return a.SpellHits != b.SpellHits ? a.SpellHits : a.RecoveryMs < b.RecoveryMs;
        });
        for (Defensive const& defensive : order)
        {
            std::vector<BurstWindow> open;
            if (defensive.Charges > 1)
            {
                std::vector<int64> fires;
                for (FightUse const& use : uses)
                    if (use.Spell == defensive.Spell && !use.PastEnd)
                        fires.push_back(std::max<int64>(0, Diff(use.StartMs, nowMs) - use.LeadMs));
                open = windows;
                std::erase_if(open, [&](BurstWindow const& window)
                    { return std::any_of(uses.begin(), uses.end(), [&](FightUse const& use) { return use.StartMs == window.StartMs; }); });
                std::stable_sort(open.begin(), open.end(), [](BurstWindow const& a, BurstWindow const& b) { return a.Chance > b.Chance; });
                uint32 const lead = std::max(leadMs, UsualLeadMs);
                for (BurstWindow const& window : open)
                {
                    fires.push_back(std::max<int64>(0, Diff(window.StartMs, nowMs) - lead));
                    if (ChargesLast(defensive, fires))
                        uses.push_back({ defensive.Spell, window.StartMs, defensive.RecoveryMs, lead, window.StartMs });
                    else
                        fires.pop_back();
                }
                continue;
            }
            for (BurstWindow const& window : windows)
                if (fits(defensive, window))
                    open.push_back(window);
            // The most the first n bursts can give, and how many of them are over in time for a use at the n-th.
            std::vector<float> most(open.size() + 1, 0.0f);
            std::vector<std::size_t> before(open.size() + 1, 0);
            for (std::size_t n = 1; n <= open.size(); ++n)
            {
                before[n] = n - 1;
                while (before[n] && Diff(open[n - 1].StartMs, open[before[n] - 1].StartMs) < int64(defensive.RecoveryMs))
                    --before[n];
                most[n] = std::max(most[n - 1], open[n - 1].Chance + most[before[n]]);
            }
            for (std::size_t n = open.size(); n;)
            {
                if (open[n - 1].Chance + most[before[n]] + 0.001f < most[n])
                {
                    --n;
                    continue;
                }
                uses.push_back({ defensive.Spell, open[n - 1].StartMs, defensive.RecoveryMs, std::max(leadMs, UsualLeadMs), open[n - 1].StartMs });
                n = before[n];
            }
        }
        std::stable_sort(uses.begin(), uses.end(), [](FightUse const& a, FightUse const& b) { return After(b.StartMs, a.StartMs); });
        return uses;
    }

    void KeepLandingHits(std::vector<TankHit>& hits, std::vector<TankHit> const& before, uint32 nowMs, uint32 sameEventMs)
    {
        constexpr uint32 StartSlackMs = 500;    // the boss's timer and the plan's clock tick apart
        std::size_t const fresh = hits.size();
        for (TankHit const& hit : before)
        {
            if (After(hit.DueMs, nowMs + StartSlackMs) || !After(hit.LandMs, nowMs))
                continue;
            if (std::none_of(hits.begin(), hits.begin() + fresh, [&](TankHit const& other)
                { return other.Key == hit.Key && std::abs(Diff(other.LandMs, hit.LandMs)) <= int64(sameEventMs); }))
                hits.push_back(hit);
        }
    }

    int32 NextTankHitMs(std::vector<TankHit> const& hits, ObjectGuid const& member, float leastDamage, uint32 nowMs, bool magic)
    {
        int64 next = -1;
        for (TankHit const& hit : hits)
            if (int64 const inMs = Diff(hit.LandMs, nowMs); hit.Member == member && hit.Damage >= leastDamage && (!magic || hit.Magic) && inMs >= 0 && (next < 0 || inMs < next))
                next = inMs;
        return int32(next);
    }

    float MarkedHitPct(std::vector<DeclaredHit> const& hits, uint32 withinMs, bool physical)
    {
        float pct = 0.0f;
        for (DeclaredHit const& hit : hits)
            if (hit.Own && hit.InMs <= withinMs && (!physical || hit.Physical))
                pct = std::max(pct, hit.Pct);
        return pct;
    }

    ThrowAnswer AnswerThrow(ThrowRisk const& risk, float healthPct, std::vector<Defensive> const& defensives)
    {
        ThrowAnswer answer;
        if (!risk.Kills(healthPct) || (!risk.Thrown && (risk.LaunchMs > THROW_ANSWER_MS || risk.Chance < LEAST_DRAWN_CHANCE)))
            return answer;
        uint32 recovery = 0;
        for (Defensive const& defensive : defensives)
        {
            if (defensive.ReadyInMs || defensive.StandsUntilMs || !defensive.SpellHits || defensive.Share <= 0.0f
                || (risk.Thrown && defensive.Share < 1.0f && !defensive.MoreHealth)
                || risk.Pct * (1.0f - defensive.Share) - risk.AbsorbPct >= healthPct)
                continue;
            if (answer.Spell && defensive.RecoveryMs >= recovery)
                continue;
            answer.Spell = defensive.Spell;
            recovery = defensive.RecoveryMs;
        }
        answer.Potion = !answer.Spell && risk.Thrown;
        return answer;
    }

    int32 NextRandomHitMs(std::vector<DeclaredHit> const& hits)
    {
        int32 next = -1;
        for (DeclaredHit const& hit : hits)
            if (next < 0 || hit.InMs < uint32(next))
                next = int32(hit.InMs);
        return next;
    }

    int32 NextBurstMs(std::vector<BurstWindow> const& bursts, uint32 nowMs)
    {
        int64 next = -1;
        for (BurstWindow const& burst : bursts)
            if (int64 const inMs = std::max<int64>(0, Diff(burst.StartMs, nowMs)); Diff(burst.EndMs, nowMs) >= 0 && (next < 0 || inMs < next))
                next = inMs;
        return int32(next);
    }

    uint32 BurstUntilMs(std::vector<BurstWindow> const& bursts, uint32 untilMs, uint32 nowMs, uint32 leadMs, uint32 flightMs)
    {
        uint32 until = untilMs && After(untilMs, nowMs) ? untilMs : 0;
        for (BurstWindow const& burst : bursts)
            if (Diff(burst.StartMs, nowMs) <= int64(leadMs) && Diff(burst.EndMs, nowMs) >= 0 && (!until || After(burst.EndMs + flightMs, until)))
                until = burst.EndMs + flightMs;
        return until;
    }

    bool KeptForFight(uint32 spell, std::vector<FightUse> const& uses, uint32 nowMs, uint32 leadMs, std::optional<uint32> againInMs)
    {
        for (FightUse const& use : uses)
            if (use.Spell == spell && !use.PastEnd && After(use.StartMs, nowMs))
                return After(use.AtMs, nowMs + leadMs) && After(nowMs + againInMs.value_or(use.RecoveryMs), use.AtMs);
        return false;
    }

    bool AnsweredByShort(std::vector<Defensive> const& shorts, uint32 landMs, uint32 nowMs, uint32 leadMs)
    {
        return std::any_of(shorts.begin(), shorts.end(), [&](Defensive const& defensive)
        {
            if (defensive.StandsUntilMs && !After(landMs, defensive.StandsUntilMs))
                return true;
            return ReadyByFire(defensive.ReadyInMs, landMs - leadMs, nowMs) && After(landMs, nowMs + leadMs);
        });
    }

    bool KeepsPlanned(HoldInput const& in)
    {
        float const dieNow = in.DieNowPct / 100.0f * in.MaxHealth;
        if (!in.LossAhead)
            return true;
        if (in.Health <= dieNow)
            return false;
        return !in.HitAhead || in.PresentLowest > dieNow || in.Health > 0.5f * in.MaxHealth;
    }

    bool HeldForWindow(uint32 spell, std::vector<Defensive> const& defensives, std::vector<DamageWindow> windows, HoldInput const& in)
    {
        std::erase_if(windows, [&](DamageWindow const& window) { return !After(window.EndMs, in.NowMs); });
        auto const own = std::find_if(defensives.begin(), defensives.end(), [&](Defensive const& defensive) { return defensive.Spell == spell; });
        if (windows.empty() || own == defensives.end() || !own->RecoveryMs || in.Health <= in.DieNowPct / 100.0f * in.MaxHealth)
            return false;

        bool const otherFirst = std::any_of(defensives.begin(), defensives.end(), [&](Defensive const& other)
        {
            if (other.Spell == spell)
                return false;
            return (other.StandsUntilMs && After(other.StandsUntilMs, in.NowMs))
                || (!other.ReadyInMs && (other.RecoveryMs < own->RecoveryMs || (other.RecoveryMs == own->RecoveryMs && other.Spell < spell)));
        });
        if (in.Danger && otherFirst)
            return true;
        if (in.Danger && in.PresentLowest <= in.DieNowPct / 100.0f * in.MaxHealth)
            return false;
        float const presentLoss = in.Danger ? std::max(0.0f, in.Health - in.PresentLowest) : 0.0f;

        std::stable_sort(windows.begin(), windows.end(), [](DamageWindow const& a, DamageWindow const& b) { return After(b.StartMs, a.StartMs); });
        // The member's health walked over the windows: the healing between them up to its maximum, less each window's damage.
        float health = in.Health;
        uint32 at = in.NowMs;
        for (DamageWindow const& window : windows)
        {
            if (After(window.StartMs, at))
            {
                health = std::min(in.MaxHealth, health + in.HealPerSec * float(Diff(window.StartMs, at)) / 1000.0f);
                at = window.StartMs;
            }
            float const after = health - window.Weight;
            health = std::max(0.0f, after);
            if (window.Fresh || after >= in.FloorPct / 100.0f * in.MaxHealth)
                continue;
            if (!After(window.StartMs, in.NowMs + in.LeadMs))
                return otherFirst;
            if (in.Danger && window.Weight <= presentLoss)
                continue;
            return After(in.NowMs + own->RecoveryMs, window.StartMs);
        }
        if (in.Danger)
            return false;
        // Through a window met at full health that is due or running the member's order answers the hit, not its rows.
        return std::any_of(windows.begin(), windows.end(), [&](DamageWindow const& window)
        {
            return window.Fresh && !After(window.StartMs, in.NowMs + in.LeadMs);
        });
    }

    bool ReadyByFire(uint32 readyInMs, uint32 fireAtMs, uint32 nowMs)
    {
        return int64(readyInMs) <= std::max<int64>(0, Diff(fireAtMs, nowMs));
    }

    std::optional<uint32> FireBeforePrison(uint32 fireAtMs, uint32 landMs, uint32 prisonMs, uint32 durationMs, uint32 nowMs)
    {
        if (!prisonMs || !After(landMs, prisonMs) || !After(fireAtMs + PRISON_LEAD_MS, prisonMs))
            return fireAtMs;
        uint32 const early = After(prisonMs - PRISON_LEAD_MS, nowMs) ? prisonMs - PRISON_LEAD_MS : nowMs;
        if (durationMs && !After(early + durationMs, landMs))
            return std::nullopt;
        return early;
    }

    bool PullForward(Snapshot const& snapshot, Lane& lane, Need& need, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        if (need.ProjectedPct > 0.0f || need.Planned || (need.CoveredUntilMs && !need.ThroughCover && !After(need.LandMs, need.CoveredUntilMs)))
            return false;
        Member const* const member = snapshot.FindMember(need.Member);
        if (!member || !member->Alive)
            return false;
        Order* order = nullptr;
        for (Order const& view : lane.Orders())
            if (view.Bot == need.Member && view.Why != Reason::Own && IsUnfired(view.State))
                order = lane.Find(view.Id);
        if (!order || !After(order->Defense.LandMs, need.LandMs))
            return false;
        auto const defensive = std::find_if(member->Defensives.begin(), member->Defensives.end(), [&](Defensive const& own) { return own.Spell == order->Spell; });
        uint32 const fireAt = After(need.LandMs - config.LeadMs, now) ? need.LandMs - config.LeadMs : now;
        if (defensive == member->Defensives.end() || defensive->StandsUntilMs || !ReadyByFire(defensive->ReadyInMs, fireAt, now)
            || After(fireAt + config.MinLeadMs, need.LandMs))
            return false;
        for (Need& other : lane.Needs())
            if (other.Order == order->Id)
                other.Order = 0;
        need.Order = order->Id;
        ++need.Orders;
        order->Defense.Caster = need.Caster;
        order->Defense.DriverSpell = need.Spell;
        order->Defense.LandMs = need.LandMs;
        order->Defense.DeadlineMs = need.LandMs;
        order->Defense.FireAtMs = fireAt;
        order->Defense.ProjectedPct = need.ProjectedPct;
        return true;
    }

    bool LeavesCost(int32 power, int32 spend, int32 cost, float regenPerSec, uint32 inMs)
    {
        return spend <= 0 || float(power - spend) + std::max(0.0f, regenPerSec) * float(inMs) / 1000.0f >= float(cost);
    }

    bool GoesOnEscape(bool holdsInPlace, bool movesCaster, bool onSelf, float share, bool endsForm)
    {
        return onSelf && share > 0.0f && !holdsInPlace && !movesCaster && !endsForm;
    }

    bool Closes(Order const& order, uint32 spell, float takesOffPct, float projectedPct, float floorPct)
    {
        return order.Spell == spell || std::min(order.Defense.ProjectedPct, projectedPct) + takesOffPct > floorPct;
    }

    float TakenOff(float healthPct, float projectedPct, float worthPct, float share)
    {
        float const hitPct = std::max(0.0f, healthPct - projectedPct);
        return share >= 1.0f ? hitPct + 100.0f : std::max(worthPct, hitPct * std::max(0.0f, share));
    }

    bool HoldsOrder(uint32 landMs, uint32 nowMs, uint32 globalMs, uint32 castMs, uint32 leadMs)
    {
        uint32 const holdsMs = std::max(globalMs, castMs);
        int64 const leftMs = Diff(landMs, nowMs);
        return holdsMs && leftMs > 0 && int64(holdsMs) > leftMs - int64(leadMs);
    }

    bool BreaksOwnCast(uint32 castLeftMs, uint32 landMs, uint32 nowMs, uint32 minLeadMs)
    {
        return Diff(landMs, nowMs) > 0 && Diff(landMs, nowMs) < int64(castLeftMs) + int64(minLeadMs);
    }

    std::vector<GuardUse> PlanGuards(std::vector<BurstWindow> bursts, std::vector<GuardHolder> const& holders, uint32 nowMs, uint32 leadMs)
    {
        std::vector<GuardUse> out;
        for (GuardHolder const& holder : holders)
            for (FightUse const& use : PlanFight(bursts, { holder.Guard }, nowMs, leadMs))
            {
                auto const burst = std::find_if(bursts.begin(), bursts.end(), [&](BurstWindow const& window) { return window.StartMs == use.StartMs; });
                out.push_back({ holder.Bot, use, burst->EndMs });
                bursts.erase(burst);
            }
        return out;
    }

    bool GuardKept(std::vector<GuardUse> const& guards, ObjectGuid bot, uint32 spell, uint32 nowMs, uint32 leadMs)
    {
        std::vector<FightUse> own;
        for (GuardUse const& guard : guards)
            if (guard.Bot == bot)
                own.push_back(guard.Use);
        return KeptForFight(spell, own, nowMs, leadMs);
    }

    namespace
    {
        /// What \a defensive does about the hit of \a need; `Unknown` for a hit it was not weighed on.
        Effect EffectOn(Defensive const& defensive, Need const& need)
        {
            return defensive.WeighedSpell && defensive.WeighedSpell == need.Spell && defensive.WeighedCaster == need.Caster ? defensive.Weighed : Effect::Unknown;
        }
    }

    std::vector<Order> PlanDefensives(Snapshot const& snapshot, Lane& lane, Config const& config)
    {
        std::vector<Order> out;
        uint32 const now = snapshot.NowMs;
        std::set<ObjectGuid> ordered;
        for (Order const& order : lane.Orders())
            if (order.Why != Reason::Own && IsUnfired(order.State))
                ordered.insert(order.Bot);

        for (Need& need : lane.Needs())
        {
            if (!After(need.LandMs, now) || Diff(now, need.LastMs) > int64(config.NeedHoldMs))
                continue;
            if (ordered.count(need.Member))
            {
                PullForward(snapshot, lane, need, config);
                continue;
            }
            need.NoDefensive = false;
            need.NoneWhy.clear();
            need.OwnStanding = false;
            if (Order const* const last = need.Order ? lane.Board().Find(need.Order) : nullptr)
                if (!IsFailed(last->State) && last->State != OrderState::Cancelled)
                    continue;
            if (need.CoveredUntilMs && !need.ThroughCover && !After(need.LandMs, need.CoveredUntilMs))
                continue;
            Member const* const member = snapshot.FindMember(need.Member);
            if (!member || !member->Alive)
                continue;

            std::set<uint32> refused;
            for (Order const& order : lane.Orders())
                if (order.Bot == need.Member && order.Why != Reason::Own && order.Defense.DriverSpell == need.Spell
                    && order.Defense.Caster == need.Caster && std::abs(Diff(order.Defense.LandMs, need.LandMs)) <= int64(config.SameHitMs)
                    && IsFailed(order.State))
                    refused.insert(order.Spell);

            Defensive const* best = nullptr;
            uint32 bestFireAt = 0;
            std::vector<std::pair<Defensive const*, uint32>> able;
            std::vector<float> worths, bars;
            bool const byWorth = need.Planned && need.Planned == need.Spell && need.Caster == need.Member;
            for (Defensive const& defensive : member->Defensives)
            {
                if (need.ThroughOwn && defensive.StandsUntilMs)
                    continue;
                if (!defensive.MoreHealth && defensive.StandsUntilMs && !After(need.LandMs, defensive.StandsUntilMs))
                {
                    need.OwnStanding = true;
                    best = nullptr;
                    break;
                }
                auto const passed = [&](std::string const& why)
                {
                    need.NoneWhy += Trinity::StringFormat("{}{}:{}", need.NoneWhy.empty() ? "" : " ", defensive.Spell, why);
                };
                if (refused.count(defensive.Spell))
                {
                    passed("refused");
                    continue;
                }
                // One kept for a later window of the fight still answers a hit that kills without it, and any answers for a planned one that failed.
                if (need.Planned && (byWorth || !refused.count(need.Planned)) ? defensive.Spell != need.Planned
                    : need.ProjectedPct > 0.0f && KeptForFight(defensive.Spell, member->Fight, now, config.LeadMs, defensive.AgainInMs))
                {
                    passed(need.Planned ? "other_planned" : "kept");
                    continue;
                }
                uint32 lead = defensive.Spell == need.Planned ? std::max(config.LeadMs, need.PlannedLeadMs) : config.LeadMs;
                if (defensive.DurationMs && defensive.DurationMs < lead + 500)
                    lead = defensive.DurationMs > config.MinLeadMs + 500 ? defensive.DurationMs - 500 : config.MinLeadMs;
                lead = std::max(lead, config.MinLeadMs);
                std::optional<uint32> const fires = FireBeforePrison(After(need.LandMs - lead, now) ? need.LandMs - lead : now, need.LandMs, member->PrisonMs,
                    defensive.DurationMs, now);
                if (!fires)
                {
                    passed("ends_in_prison");
                    continue;
                }
                uint32 const fireAt = *fires;
                if (Diff(fireAt, now) < int64(defensive.ReadyInMs))
                {
                    passed(Trinity::StringFormat("not_ready({})", defensive.ReadyInMs));
                    continue;
                }
                if (!need.Planned && EffectOn(defensive, need) == Effect::Nothing)
                {
                    passed("no_effect");
                    continue;
                }
                able.emplace_back(&defensive, fireAt);
            }
            if (need.OwnStanding)
                continue;
            // One that answers the hit alone goes before one that only eases it.
            if (!need.Planned && std::any_of(able.begin(), able.end(), [&](auto const& one) { return EffectOn(*one.first, need) == Effect::Answers; }))
                std::erase_if(able, [&](auto const& one) { return EffectOn(*one.first, need) == Effect::Eases; });
            for (auto const& [defensive, fireAt] : able)
            {
                worths.push_back(defensive->WorthPct);
                bars.push_back(defensive->BarPct);
                if (!best || defensive->RecoveryMs < best->RecoveryMs
                    || (defensive->RecoveryMs == best->RecoveryMs && defensive->Spell < best->Spell))
                {
                    best = defensive;
                    bestFireAt = fireAt;
                }
            }
            if (std::optional<std::size_t> const fittest = BotDefensiveValue::Fittest(need.ProjectedPct, worths, bars))
                std::tie(best, bestFireAt) = able[*fittest];
            if (!best)
            {
                need.NoDefensive = true;
                continue;
            }

            Order order;
            order.Kind = OrderKind::Defensive;
            order.Bot = member->Guid;
            order.BotName = member->Name;
            order.Party = member->Party;
            order.Target = member->Guid;
            order.Spell = best->Spell;
            order.Attempt = uint8(std::min<uint32>(need.Orders, 255));
            order.Replaces = need.Order;
            order.Defense.Caster = need.Caster;
            order.Defense.DriverSpell = need.Spell;
            order.Defense.LandMs = need.LandMs;
            order.Defense.FireAtMs = bestFireAt;
            order.Defense.DeadlineMs = need.LandMs;
            order.Defense.ProjectedPct = need.ProjectedPct;
            order.Defense.DurationMs = best->DurationMs;
            order.Defense.RecoveryMs = best->RecoveryMs;
            out.push_back(std::move(order));
            ordered.insert(member->Guid);
        }
        return out;
    }
}

namespace BotLustPlan
{
    namespace
    {
        bool IsLust(Order const& order) { return order.Kind == OrderKind::Lust; }
    }

    Party const* Snapshot::FindParty(ObjectGuid guid) const
    {
        for (Party const& party : Parties)
            if (party.Guid == guid)
                return &party;
        return nullptr;
    }

    Order* Lane::Find(uint64 id)
    {
        Order* const order = _board.Find(id);
        return order && IsLust(*order) ? order : nullptr;
    }

    uint64 Lane::Fire(ObjectGuid bot, uint32 spell, uint32 nowMs)
    {
        for (Order const& view : Orders())
            if (view.Bot == bot && view.Why != Reason::Own && IsUnfired(view.State))
            {
                Order& order = *_board.Find(view.Id);
                order.Lust.FiredMs = nowMs;
                order.Spell = spell;
                _board.SetState(order, OrderState::Fired, Reason::None, nowMs);
                return order.Id;
            }
        return 0;
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        for (Order const& view : Orders())
        {
            if (view.Why == Reason::Own || !IsOpen(view.State))
                continue;
            Order& order = *_board.Find(view.Id);
            Party const* const party = snapshot.FindParty(order.Party);
            bool const samePull = party && party->Engaged && party->PullMs == order.Lust.PullMs;
            if (order.State == OrderState::Fired)
            {
                if (samePull && party->Spent)
                {
                    order.Lust.Buffed = party->Buffed;
                    _board.SetState(order, OrderState::Landed, Reason::None, now);
                }
                else if (Diff(now, order.Lust.FiredMs) > int64(config.OutcomeMs))
                    _board.SetState(order, OrderState::Missed, Reason::NoOutcome, now);
                continue;
            }
            if (!samePull)
                _board.SetState(order, OrderState::Cancelled, Reason::WindowClosed, now);
            else if (party->Spent)
                _board.SetState(order, OrderState::Cancelled, Reason::Covered, now);
            else if (order.State == OrderState::Issued && Diff(now, order.StateMs) > int64(config.AckTimeoutMs))
                _board.SetState(order, OrderState::Refused, Reason::Unknown, now);
            else if (After(now, order.Lust.DeadlineMs))
                _board.SetState(order, OrderState::Expired, Reason::Deadline, now);
        }

        // A lust seen with no order of the pull fired: the rotation's own row, or another member's.
        for (Party const& party : snapshot.Parties)
        {
            if (!party.Engaged || !party.Spent)
                continue;
            std::pair<ObjectGuid, uint32> const key{ party.Guid, party.PullMs };
            if (std::find(_state.OwnRecorded.begin(), _state.OwnRecorded.end(), key) != _state.OwnRecorded.end())
                continue;
            _state.OwnRecorded.push_back(key);
            bool fired = false;
            for (Order const& order : Orders())
                if (order.Party == party.Guid && order.Lust.PullMs == party.PullMs && order.Lust.FiredMs)
                    fired = true;
            if (fired)
                continue;
            Order own;
            own.Kind = OrderKind::Lust;
            own.Bot = party.SpentBy;
            own.BotName = party.SpentByName;
            own.Party = party.Guid;
            own.Target = party.Boss;
            own.TargetEntry = party.BossEntry;
            own.Spell = party.SpentSpell;
            own.IssuedMs = now;
            own.Lust.PullMs = party.PullMs;
            own.Lust.PlanAtMs = party.EntryAtMs;
            own.Lust.FiredMs = now;
            own.Lust.Buffed = party.Buffed;
            Order& added = _board.Add(std::move(own));
            _board.SetState(added, OrderState::Landed, Reason::Own, now);
        }
        std::erase_if(_state.OwnRecorded, [&](std::pair<ObjectGuid, uint32> const& key)
        {
            Party const* const party = snapshot.FindParty(key.first);
            return !party || !party->Engaged || party->PullMs != key.second;
        });

        _board.EraseIf([&](Order const& order)
        {
            return IsLust(order) && !IsOpen(order.State) && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
    }

    void Lane::Commit(std::vector<Order> orders)
    {
        for (Order& order : orders)
        {
            uint32 const now = order.IssuedMs;
            _board.Issue(std::move(order), now);
        }
    }

    Order const* Lane::OpenOrderOf(ObjectGuid party, uint32 pullMs) const
    {
        for (Order const& order : Orders())
            if (order.Party == party && order.Lust.PullMs == pullMs && order.Why != Reason::Own && IsOpen(order.State))
                return &order;
        return nullptr;
    }

    uint32 Lane::OrdersOf(ObjectGuid party, uint32 pullMs, Order const** last) const
    {
        uint32 count = 0;
        if (last)
            *last = nullptr;
        for (Order const& order : Orders())
            if (order.Party == party && order.Lust.PullMs == pullMs && order.Why != Reason::Own)
            {
                ++count;
                if (last)
                    *last = &order;
            }
        return count;
    }

    bool AskedAgain(Order const& order, uint32 nowMs)
    {
        return order.State == OrderState::Refused && !order.Lust.FiredMs && BotOrder::Passes(order.Why)
            && Diff(nowMs, order.StateMs) >= int64(REFUSED_AGAIN_MS);
    }

    std::vector<Order> PlanLust(Snapshot const& snapshot, Lane const& lane)
    {
        std::vector<Order> out;
        uint32 const now = snapshot.NowMs;
        for (Party const& party : snapshot.Parties)
        {
            if (!party.Engaged || party.Spent || !party.EntryId || party.Bot.IsEmpty() || !party.Spell)
                continue;
            uint32 const deadline = party.PullMs + std::max(party.EntryEndMs, party.EntryAtMs);
            if (!After(deadline, now) || lane.OpenOrderOf(party.Guid, party.PullMs))
                continue;
            Order const* last = nullptr;
            uint32 const attempts = lane.OrdersOf(party.Guid, party.PullMs, &last);
            // A member is asked once in a pull, and again after a refusal that passes: what it cast is never ordered twice.
            bool const askedBefore = std::ranges::any_of(lane.Orders(), [&](Order const& order)
            {
                return order.Party == party.Guid && order.Lust.PullMs == party.PullMs && order.Bot == party.Bot && order.Why != Reason::Own
                    && !AskedAgain(order, now);
            });
            if (askedBefore)
                continue;
            Order order;
            order.Kind = OrderKind::Lust;
            order.Bot = party.Bot;
            order.BotName = party.BotName;
            order.Party = party.Guid;
            order.Target = party.Boss;
            order.TargetEntry = party.BossEntry;
            order.Spell = party.Spell;
            order.IssuedMs = now;
            order.Attempt = uint8(std::min<uint32>(attempts, 255));
            order.Replaces = last ? last->Id : 0;
            order.Lust.PullMs = party.PullMs;
            order.Lust.PlanAtMs = party.EntryAtMs;
            order.Lust.FireAtMs = party.PullMs + party.EntryAtMs;
            order.Lust.DeadlineMs = deadline;
            order.Lust.Candidates = party.Candidates;
            out.push_back(std::move(order));
        }
        return out;
    }
}
