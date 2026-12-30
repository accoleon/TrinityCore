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

#include "BotTargetPlanner.h"
#include "BotCasterEscort.h"
#include "BotStrikeShare.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>

namespace BotTargetPlan
{
    Enemy const* Party::FindEnemy(ObjectGuid guid) const
    {
        for (Enemy const& enemy : Enemies)
            if (enemy.Guid == guid)
                return &enemy;
        return nullptr;
    }

    Dealer const* Party::FindDealer(ObjectGuid bot) const
    {
        for (Dealer const& dealer : Dealers)
            if (dealer.Bot == bot)
                return &dealer;
        return nullptr;
    }

    Party const* Snapshot::FindParty(ObjectGuid guid) const
    {
        for (Party const& party : Parties)
            if (party.Guid == guid)
                return &party;
        return nullptr;
    }

    // ---- Lane -------------------------------------------------------------------------------------------------------

    Order const* Lane::OpenOrderOf(ObjectGuid bot) const
    {
        for (Order const& order : Orders())
            if (order.Bot == bot && IsOpen(order.State))
                return &order;
        return nullptr;
    }

    bool Lane::HasOpen(ObjectGuid target, TargetRole role) const
    {
        for (Order const& order : Orders())
            if (order.Target == target && order.Pick.Role == role && IsOpen(order.State))
                return true;
        return false;
    }

    void Lane::ReportDamage(uint64 id, uint64 damage, uint32 nowMs)
    {
        Order* const order = _board.Find(id);
        if (!order || order->Kind != OrderKind::Target || !IsOpen(order->State) || damage <= order->Pick.Damage)
            return;
        order->Pick.Damage = damage;
        if (!order->Pick.FirstDamageMs)
            order->Pick.FirstDamageMs = nowMs;
    }

    void Lane::Ack(uint64 id, Reason refusal, uint32 nowMs)
    {
        Order* const order = _board.Find(id);
        if (!order || order->Kind != OrderKind::Target)
            return;
        // It died to this order's damage before the lane saw the first hit: the order is carried out.
        if (refusal == Reason::TargetDead && order->Pick.Damage)
        {
            Close(*order, Reason::TargetGone, nowMs);
            return;
        }
        _board.Ack(id, refusal, nowMs);
    }

    void Lane::Close(Order& order, Reason why, uint32 nowMs)
    {
        if (!IsOpen(order.State))
            return;
        order.Pick.ClosedBy = why;
        if (order.Pick.Role == TargetRole::Hold)
        {
            // A hold is kept when its bot dealt no damage to the unit.
            _board.SetState(order, order.Pick.Damage ? OrderState::Missed : OrderState::Landed, why, nowMs);
            return;
        }
        _board.SetState(order, order.Pick.Damage ? OrderState::Landed : OrderState::Missed, order.Pick.Damage ? why : Reason::NoOutcome,
            nowMs);
    }

    bool Lane::NothingComes(Order const& order, Dealer const& dealer, Config const& config, uint32 nowMs)
    {
        auto const [itr, fresh] = _state.UnhitOrders.try_emplace(order.Id);
        Unhit& unhit = itr->second;
        if (fresh || dealer.FightDamage < unhit.FightDamage)
        {
            float yd = 0.0f;
            for (Reach const& reach : dealer.Reaches)
                if (reach.Enemy == order.Target)
                    yd = reach.WalkToStrikeYd();
            unhit = { nowMs, uint32(yd / config.RunYdPerSec * 1000.0f), dealer.FightDamage };
            return false;
        }
        return dealer.FightDamage > unhit.FightDamage && Diff(nowMs, unhit.SinceMs) > int64(config.NoHitMs + unhit.WalkMs);
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        for (Order& order : _board.Of(OrderKind::Target))
        {
            if (!IsOpen(order.State))
                continue;
            Party const* const party = snapshot.FindParty(order.Party);
            Dealer const* const dealer = party ? party->FindDealer(order.Bot) : nullptr;
            Enemy const* const enemy = party ? party->FindEnemy(order.Target) : nullptr;
            if (!party)
            {
                Close(order, Reason::NeedGone, now);
                continue;
            }
            if (!dealer || !dealer->Alive)
            {
                if (IsUnfired(order.State) && !order.Pick.Damage)
                    _board.SetState(order, OrderState::Refused, Reason::Dead, now);
                else
                    Close(order, Reason::Dead, now);
                continue;
            }
            if (!enemy)
            {
                Close(order, Reason::TargetGone, now);
                continue;
            }
            if (order.State == OrderState::Issued && Diff(now, order.StateMs) > int64(config.AckTimeoutMs))
            {
                _board.SetState(order, OrderState::Refused, Reason::Unknown, now);
                continue;
            }
            if (order.State == OrderState::Accepted && order.Pick.Damage && order.Pick.Role != TargetRole::Hold)
                _board.SetState(order, OrderState::Fired, Reason::None, now);
            else if (order.State == OrderState::Accepted && party->Trash && dealer->Role == MemberRole::Dealer
                && (order.Pick.Role == TargetRole::Focus || order.Pick.Role == TargetRole::Guard) && !(party->Summoner && order.Target == party->Priority)
                && NothingComes(order, *dealer, config, now))
                _board.SetState(order, OrderState::Refused, Reason::NoOutcome, now);
        }
        std::erase_if(_state.UnhitOrders, [&](auto const& entry)
        {
            Order const* const order = _board.Find(entry.first);
            return !order || order->State != OrderState::Accepted;
        });

        // Refusals: every refused order not yet noted.
        for (Order const& order : Orders())
        {
            if (order.State != OrderState::Refused)
                continue;
            bool known = false;
            for (Refusal const& refusal : _state.Refusals)
                if (refusal.OrderId == order.Id)
                    known = true;
            if (!known)
                _state.Refusals.push_back({ order.Bot, order.Target, now + (order.Why == Reason::NoOutcome ? config.NoHitHoldMs : config.RetryHoldMs), order.Id, order.Attempt, false });
        }
        std::erase_if(_state.Refusals, [&](Refusal const& refusal)
        {
            return !After(refusal.UntilMs, now) && (refusal.Replaced || Diff(now, refusal.UntilMs) > int64(config.KeepMs));
        });
        _board.EraseIf([&](Order const& order)
        {
            return order.Kind == OrderKind::Target && !IsOpen(order.State) && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
    }

    void Lane::Commit(Snapshot const& snapshot, std::vector<Order> const& plan, Config const& /*config*/)
    {
        uint32 const now = snapshot.NowMs;
        std::set<uint64> kept;
        for (Order const& order : plan)
            if (order.Id)
                kept.insert(order.Id);
        for (Order& order : _board.Of(OrderKind::Target))
            if (IsOpen(order.State) && !kept.count(order.Id))
                Close(order, Reason::OtherOrder, now);
        for (Order const& order : plan)
        {
            if (order.Id)
                continue;
            if (order.Replaces)
                for (Refusal& refusal : _state.Refusals)
                    if (refusal.OrderId == order.Replaces)
                        refusal.Replaced = true;
            _board.Issue(order, now);
        }
        _state.Parties.clear();
        for (Party const& party : snapshot.Parties)
            _state.Parties.push_back(party.Guid);
    }

    bool Lane::Planned(ObjectGuid party) const
    {
        return std::find(_state.Parties.begin(), _state.Parties.end(), party) != _state.Parties.end();
    }

    // ---- the plan ---------------------------------------------------------------------------------------------------

    Enemy const* FocusOf(Party const& party)
    {
        Enemy const* focus = nullptr;
        for (Enemy const& enemy : party.Enemies)
        {
            if (enemy.Kind != UnitKind::Priority || enemy.NoDamage || !enemy.Health)
                continue;
            if (!focus || enemy.Rank < focus->Rank || (enemy.Rank == focus->Rank && enemy.SpawnOrder < focus->SpawnOrder))
                focus = &enemy;
        }
        if (focus)
            return focus;
        for (Enemy const& enemy : party.Enemies)
            if (enemy.Kind == UnitKind::Boss && !enemy.NoDamage && enemy.Health)
                return &enemy;
        std::vector<Enemy const*> const carried = CarriedOf(party);
        return carried.empty() ? nullptr : carried.front();
    }

    std::vector<Enemy const*> CarriedOf(Party const& party)
    {
        std::vector<Enemy const*> carried;
        for (Enemy const& enemy : party.Enemies)
            if (enemy.Kind == UnitKind::Carried && !enemy.NoDamage && enemy.Health)
                carried.push_back(&enemy);
        std::sort(carried.begin(), carried.end(), [](Enemy const* a, Enemy const* b)
        {
            return a->Rank != b->Rank ? a->Rank < b->Rank : a->SpawnOrder < b->SpawnOrder;
        });
        return carried;
    }

    bool OutlivesCleave(Enemy const& enemy, float longSec, float watchSec)
    {
        return enemy.Kind == UnitKind::Carried && enemy.HurtsParty && enemy.Health && !enemy.NoDamage && enemy.WatchedSec >= watchSec
            && enemy.OwnPerSec >= 0.0f && float(enemy.Health + enemy.Shield) > longSec * enemy.OwnPerSec;
    }

    bool NeedsGuard(Party const& party, Enemy const& enemy, float gapYd)
    {
        if (enemy.Kind != UnitKind::Carried || !enemy.GuardCaster || !enemy.Health || enemy.NoDamage)
            return false;
        bool boss = false;
        for (Enemy const& other : party.Enemies)
        {
            if (!other.Health || other.NoDamage)
                continue;
            if (other.Kind == UnitKind::Priority)
                return false;
            if (other.Kind != UnitKind::Boss)
                continue;
            boss = true;
            if (std::hypot(other.X - enemy.X, other.Y - enemy.Y) - other.CombatReach - enemy.CombatReach <= gapYd)
                return false;
        }
        return boss;
    }

    std::vector<Enemy const*> SplitBosses(Party const& party, Enemy const& focus, float gapYd)
    {
        std::vector<Enemy const*> bosses;
        if (focus.Kind != UnitKind::Boss)
            return bosses;
        for (Enemy const& enemy : party.Enemies)
        {
            if (enemy.Kind != UnitKind::Boss || enemy.NoDamage || !enemy.Health)
                continue;
            float const gap = std::hypot(enemy.X - focus.X, enemy.Y - focus.Y) - enemy.CombatReach - focus.CombatReach;
            if (&enemy == &focus || gap <= gapYd)
                bosses.push_back(&enemy);
        }
        if (bosses.size() < 2)
            bosses.clear();
        return bosses;
    }

    namespace
    {
        bool Refused(Lane const& lane, ObjectGuid bot, ObjectGuid target, uint32 now)
        {
            for (Refusal const& refusal : lane.Lanes().Refusals)
                if (refusal.Bot == bot && refusal.Target == target && After(refusal.UntilMs, now))
                    return true;
            return false;
        }

        Reach const* ReachOf(Dealer const& dealer, ObjectGuid enemy)
        {
            for (Reach const& reach : dealer.Reaches)
                if (reach.Enemy == enemy)
                    return dealer.Held && !reach.FromSpot && !reach.Frees ? nullptr : &reach;
            return nullptr;
        }

        /// The kill-first creature each dealer of \a free without one goes to, where several alike ones that hold nobody live (`BotStrikeShare`): \a firstOf the one
        /// it would take by itself, \a orderedOn the one it is ordered on. Empty where there is nothing to share out, or more than the search takes.
        template <typename First, typename Strikable, typename Rate, typename Ordered>
        std::map<ObjectGuid, ObjectGuid> ShareAlike(Party const& party, std::vector<Dealer const*> const& free, First const& firstOf, Strikable const& strikable,
            Rate const& rateOf, Ordered const& orderedOn, float runYdPerSec)
        {
            std::map<ObjectGuid, ObjectGuid> shares;
            Enemy const* like = nullptr;
            for (Dealer const* dealer : free)
                if (Enemy const* const on = party.FindEnemy(orderedOn(*dealer)); !on || !strikable(*dealer, *on))
                    if (Enemy const* const first = firstOf(*dealer); first && !first->Prison && (!like || first->Rank < like->Rank))
                        like = first;
            if (!like)
                return shares;
            std::vector<Enemy const*> alike;
            for (Enemy const& enemy : party.Enemies)
                if (enemy.KillFirst && !enemy.Prison && !enemy.NoDamage && enemy.Health && enemy.Entry == like->Entry && enemy.Rank == like->Rank)
                    alike.push_back(&enemy);
            if (alike.size() < 2 || alike.size() > BotStrikeShare::MOST_MARKS)
                return shares;
            // Of two equally good ones the one summoned first.
            std::ranges::sort(alike, std::less<>(), &Enemy::SpawnOrder);
            std::vector<BotStrikeShare::Mark> marks;
            for (Enemy const* enemy : alike)
                marks.push_back({ float(enemy->Health), enemy->X, enemy->Y });
            std::vector<BotStrikeShare::Hand> hands;
            std::vector<Dealer const*> dealers;
            for (Dealer const* dealer : free)
            {
                ObjectGuid const ordered = orderedOn(*dealer);
                Enemy const* const on = party.FindEnemy(ordered);
                bool const keeps = on && strikable(*dealer, *on);
                if (Enemy const* const first = keeps ? on : firstOf(*dealer); !first || first->Entry != like->Entry || first->Rank != like->Rank)
                    continue;
                BotStrikeShare::Hand hand;
                hand.PerSec = std::max(1.0f, rateOf(*dealer));
                hand.Ranged = dealer->Ranged;
                for (std::size_t m = 0; m < alike.size(); ++m)
                {
                    hand.WalkSec[m] = strikable(*dealer, *alike[m]) ? ReachOf(*dealer, alike[m]->Guid)->WalkToStrikeYd() / std::max(1.0f, runYdPerSec) : -1.0f;
                    if (keeps && alike[m] == on)
                        hand.On = int(m);
                }
                hands.push_back(hand);
                dealers.push_back(dealer);
            }
            // The tank strikes the nearest one within its melee reach and walks to none: what it takes needs fewer dealers.
            for (Dealer const& tank : party.Dealers)
            {
                if (tank.Role != MemberRole::Tank || !tank.Alive || !tank.CanAct || dealers.empty() || hands.size() >= BotStrikeShare::MOST_HANDS)
                    continue;
                BotStrikeShare::Hand hand;
                hand.PerSec = std::max(1.0f, rateOf(tank));
                float nearestYd = std::numeric_limits<float>::max();
                for (std::size_t m = 0; m < alike.size(); ++m)
                {
                    Reach const* const reach = ReachOf(tank, alike[m]->Guid);
                    hand.WalkSec[m] = reach && reach->FromSpot ? 0.0f : -1.0f;
                    if (hand.WalkSec[m] >= 0.0f && reach->DistanceYd < nearestYd)
                    {
                        nearestYd = reach->DistanceYd;
                        hand.On = int(m);
                    }
                }
                if (hand.On >= 0)
                    hands.push_back(hand);
            }
            BotStrikeShare::Choice const choice = BotStrikeShare::Share(hands, marks, runYdPerSec);
            for (std::size_t h = 0; h < dealers.size() && h < choice.On.size(); ++h)
                if (choice.On[h] >= 0 && hands[h].On < 0)
                    shares[dealers[h]->Bot] = alike[choice.On[h]]->Guid;
            return shares;
        }
    }

    Watched Lane::Watch(ObjectGuid enemy, uint64 health, uint32 nowMs)
    {
        constexpr uint32 SampleMs = 1000;
        constexpr uint32 StaleMs = 10000;
        constexpr float NewWeight = 0.4f;
        std::erase_if(_state.Enemies, [&](auto const& entry) { return After(nowMs, entry.second.AtMs + StaleMs); });
        auto const [itr, fresh] = _state.Enemies.try_emplace(enemy, Watched{ nowMs, nowMs, health, 0.0f });
        Watched& watched = itr->second;
        if (uint32 const ms = nowMs - watched.AtMs; !fresh && ms >= SampleMs)
        {
            float const loss = health < watched.Health ? float(double(watched.Health - health) * 1000.0 / double(ms)) : 0.0f;
            watched.LossPerSec = watched.AtMs == watched.SinceMs ? loss : watched.LossPerSec + NewWeight * (loss - watched.LossPerSec);
            watched.AtMs = nowMs;
            watched.Health = health;
        }
        return watched;
    }

    ObjectGuid Lane::PriorityOf(ObjectGuid party) const
    {
        auto const itr = _state.Priority.find(party);
        return itr == _state.Priority.end() ? ObjectGuid::Empty : itr->second;
    }

    void Lane::SetPriority(ObjectGuid party, ObjectGuid enemy)
    {
        if (enemy.IsEmpty())
            _state.Priority.erase(party);
        else
            _state.Priority[party] = enemy;
    }

    bool Lane::IsSummoner(ObjectGuid party, ObjectGuid enemy) const
    {
        auto const itr = _state.Summoners.find(party);
        return itr != _state.Summoners.end() && std::find(itr->second.begin(), itr->second.end(), enemy) != itr->second.end();
    }

    void Lane::SetSummoners(ObjectGuid party, std::vector<ObjectGuid> enemies)
    {
        if (enemies.empty())
            _state.Summoners.erase(party);
        else
            _state.Summoners[party] = std::move(enemies);
    }

    bool Lane::IsRaging(ObjectGuid party, ObjectGuid enemy) const
    {
        auto const itr = _state.Raging.find(party);
        return itr != _state.Raging.end() && std::find(itr->second.begin(), itr->second.end(), enemy) != itr->second.end();
    }

    void Lane::SetRaging(ObjectGuid party, std::vector<ObjectGuid> enemies)
    {
        if (enemies.empty())
            _state.Raging.erase(party);
        else
            _state.Raging[party] = std::move(enemies);
    }

    std::map<ObjectGuid, BotStrikeOrder::Progress>& Lane::Strikes()
    {
        return _state.Strikes;
    }

    std::map<ObjectGuid, ObjectGuid>& Lane::Finishers()
    {
        return _state.Finishers;
    }

    std::map<ObjectGuid, ObjectGuid>& Lane::Marked()
    {
        return _state.Marked;
    }

    std::vector<uint32> Lane::StrikesAhead(ObjectGuid member) const
    {
        auto const itr = _state.Strikes.find(member);
        return itr == _state.Strikes.end() ? std::vector<uint32>() : itr->second.Ahead;
    }

    bool Lane::StrikesByOrder(ObjectGuid member) const
    {
        auto const itr = _state.Strikes.find(member);
        return itr != _state.Strikes.end() && !itr->second.On.IsEmpty();
    }

    std::map<ObjectGuid, std::string>& Lane::KeptOff()
    {
        return _state.KeptOff;
    }

    std::map<ObjectGuid, std::string>& Lane::NoEscort()
    {
        return _state.NoEscort;
    }

    std::vector<Order> Plan(Snapshot const& snapshot, Lane const& lane, Config const& config)
    {
        std::vector<Order> plan;
        uint32 const now = snapshot.NowMs;
        std::set<uint64> replacedTaken;
        for (Party const& party : snapshot.Parties)
        {
            std::vector<Dealer const*> free;
            std::vector<float> rates;
            std::vector<Dealer const*> others;  // healers and tanks: the focus only
            for (Dealer const& dealer : party.Dealers)
                if (dealer.Alive && dealer.CanAct)
                {
                    if (dealer.Role != MemberRole::Dealer)
                    {
                        others.push_back(&dealer);
                        continue;
                    }
                    free.push_back(&dealer);
                    if (dealer.RatePerSec > 0.0f)
                        rates.push_back(dealer.RatePerSec);
                }
            float median = config.DefaultRatePerSec;
            if (!rates.empty())
            {
                std::sort(rates.begin(), rates.end());
                median = rates[rates.size() / 2];
            }
            auto const rateOf = [&](Dealer const& dealer) { return dealer.RatePerSec > 0.0f ? dealer.RatePerSec : median; };

            // A new order on \a target, or the bot's open order when it already holds it in the same role.
            auto const give = [&](Dealer const& dealer, Enemy const& target, TargetRole role, uint8 share, uint32 needRate, float etaSec)
            {
                Order order;
                if (Order const* const open = lane.OpenOrderOf(dealer.Bot); open && open->Target == target.Guid
                    && open->Pick.Role == role && open->Party == party.Guid)
                {
                    order = *open;
                    plan.push_back(order);
                    return;
                }
                order.Kind = OrderKind::Target;
                order.Bot = dealer.Bot;
                order.BotName = dealer.Name;
                order.Party = party.Guid;
                order.Target = target.Guid;
                order.TargetEntry = target.Entry;
                order.Pick.Role = role;
                order.Pick.TargetName = target.Name;
                order.Pick.Share = share;
                order.Pick.NeedRate = needRate;
                order.Pick.EtaMs = uint32(std::max(0.0f, etaSec) * 1000.0f);
                // The slot a refused dealer left on this target: this order reassigns it.
                for (Refusal const& refusal : lane.Lanes().Refusals)
                    if (!refusal.Replaced && refusal.Target == target.Guid && refusal.Bot != dealer.Bot && !replacedTaken.count(refusal.OrderId))
                    {
                        order.Replaces = refusal.OrderId;
                        order.Attempt = uint8(refusal.Attempt + 1);
                        replacedTaken.insert(refusal.OrderId);
                        break;
                    }
                plan.push_back(order);
            };

            // The walking adds, in order of arrival (none under the boss-through strategy).
            std::vector<Enemy const*> walking;
            for (Enemy const& enemy : party.Enemies)
                if (!party.BossThrough && enemy.Kind == UnitKind::Walking && enemy.Health && !enemy.NoDamage)
                    walking.push_back(&enemy);
            std::sort(walking.begin(), walking.end(), [](Enemy const* a, Enemy const* b)
            {
                return a->EtaSec != b->EtaSec ? a->EtaSec < b->EtaSec : a->SpawnOrder < b->SpawnOrder;
            });

            Enemy const* const focus = FocusOf(party);
            // A priority add away from the bosses while a boss takes damage: the melee dealers stay on the bosses.
            Enemy const* meleeFocus = nullptr;
            if (focus && focus->Kind == UnitKind::Priority && !focus->KillFirst && !party.AddShield)
            {
                bool away = true;
                Enemy const* nearest = nullptr;
                float nearestGap = 0.0f;
                for (Enemy const& enemy : party.Enemies)
                {
                    if (enemy.Kind != UnitKind::Boss || enemy.NoDamage || !enemy.Health)
                        continue;
                    float const gap = std::hypot(enemy.X - focus->X, enemy.Y - focus->Y) - enemy.CombatReach - focus->CombatReach;
                    if (gap <= config.MeleeAddGapYd)
                        away = false;
                    if (!nearest || gap < nearestGap)
                    {
                        nearest = &enemy;
                        nearestGap = gap;
                    }
                }
                // Only while a ranged dealer can take the add: a party of melee dealers walks to it.
                bool const rangedTakes = std::any_of(party.Dealers.begin(), party.Dealers.end(), [&](Dealer const& dealer)
                {
                    return dealer.Role == MemberRole::Dealer && dealer.Ranged && dealer.Alive && ReachOf(dealer, focus->Guid)
                        && !Refused(lane, dealer.Bot, focus->Guid, now);
                });
                if (away && rangedTakes)
                    meleeFocus = nearest;
            }
            auto const meleeStays = [&](Dealer const& dealer) { return meleeFocus && !dealer.Ranged; };
            uint32 const maxPerAdd = focus && focus->Kind == UnitKind::Priority ? std::min(config.MaxPerAdd, config.MaxPerAddWhileFocusAdd)
                : config.MaxPerAdd;
            std::set<ObjectGuid> taken;
            // Who strikes which kill-first creature: every dealer that reaches one, the first of the guide's list, of alike ones the nearest. It strikes that
            // one until it is dead.
            std::map<ObjectGuid, ObjectGuid> shared;
            // What the dealers other than \a dealer add to \a prison's loss: those ordered on it by now, and those whose open order on it is not decided yet.
            auto const aimedPerSec = [&](Dealer const& dealer, Enemy const& prison)
            {
                float rate = 0.0f;
                for (Dealer const* other : free)
                {
                    if (other == &dealer)
                        continue;
                    auto const share = shared.find(other->Bot);
                    Order const* const open = share == shared.end() ? lane.OpenOrderOf(other->Bot) : nullptr;
                    if (share != shared.end() ? share->second == prison.Guid : open && open->Target == prison.Guid)
                        rate += other->AimPerSec;
                }
                return rate;
            };
            // A dealer on a prison stays on it, and one that reaches nothing of the pack from its own loses nothing by it.
            auto const leftToArea = [&](Dealer const& dealer, Enemy const& enemy)
            {
                if (!enemy.Prison || dealer.PackBarred)
                    return false;
                Order const* const open = lane.OpenOrderOf(dealer.Bot);
                return !(open && open->Target == enemy.Guid) && LeftToArea(enemy, aimedPerSec(dealer, enemy));
            };
            auto const strikable = [&](Dealer const& dealer, Enemy const& enemy)
            {
                return !leftToArea(dealer, enemy) && enemy.KillFirst && !enemy.NoDamage && enemy.Health && ReachOf(dealer, enemy.Guid) && !Refused(lane, dealer.Bot, enemy.Guid, now);
            };
            auto const keyOf = [&](Dealer const& dealer, Enemy const& enemy) { return std::make_tuple(enemy.Rank, enemy.Among, ReachOf(dealer, enemy.Guid)->WalkToStrikeYd(), enemy.SpawnOrder); };
            auto const firstOf = [&](Dealer const& dealer)
            {
                Enemy const* first = nullptr;
                for (Enemy const& enemy : party.Enemies)
                    if (strikable(dealer, enemy) && (!first || keyOf(dealer, enemy) < keyOf(dealer, *first)))
                        first = &enemy;
                return first;
            };
            // Several alike ones that hold nobody are shared out together, round the dealers that strike one already.
            std::map<ObjectGuid, ObjectGuid> const together = ShareAlike(party, free, firstOf, strikable, rateOf,
                [&](Dealer const& dealer) { Order const* const open = lane.OpenOrderOf(dealer.Bot); return open && open->Party == party.Guid && open->Pick.Role == TargetRole::Focus ? open->Target : ObjectGuid::Empty; },
                config.RunYdPerSec);
            auto const struck = [&](Dealer const& dealer, Enemy const& enemy) { return enemy.Prison && StruckPrison(enemy.Among) && strikable(dealer, enemy); };
            // Whether the dealers that reach no other prison a strike kills in break \a prison from their places in time, without \a dealer.
            auto const brokenInTime = [&](Dealer const& dealer, Enemy const& prison)
            {
                float rate = 0.0f;
                for (Dealer const* other : free)
                    if (other != &dealer && struck(*other, prison) && ReachOf(*other, prison.Guid)->WalkToStrikeYd() <= 0.0f
                        && std::ranges::none_of(party.Enemies, [&](Enemy const& enemy) { return enemy.Guid != prison.Guid && struck(*other, enemy); }))
                        rate += rateOf(*other);
                return rate * prison.DueSec >= float(prison.Health);
            };
            // The prison \a dealer strikes in place of \a on, which holds another dealer in a strike: the healer's when those that reach it break it in time, but not
            // both one after the other; else, where others break this one in time, the first that nobody else does. Null: it strikes \a on.
            auto const insteadOf = [&](Dealer const& dealer, Enemy const& on) -> Enemy const*
            {
                if (on.Holds != MemberRole::Dealer || on.DueSec <= 0.0f || !struck(dealer, on))
                    return nullptr;
                Enemy const* next = nullptr;
                bool const broken = brokenInTime(dealer, on);
                for (Enemy const& enemy : party.Enemies)
                {
                    if (enemy.Guid == on.Guid || !struck(dealer, enemy) || ReachOf(dealer, enemy.Guid)->WalkToStrikeYd() >= enemy.DueSec * config.RunYdPerSec)
                        continue;
                    if (enemy.Holds == MemberRole::Healer)
                    {
                        float rate = 0.0f;
                        for (Dealer const* other : free)
                            if (struck(*other, enemy))
                                rate += rateOf(*other);
                        if (float const breaks = rate * enemy.DueSec; float(enemy.Health) <= breaks && float(enemy.Health + on.Health) > breaks)
                            return &enemy;
                    }
                    if (broken && !brokenInTime(dealer, enemy) && (!next || keyOf(dealer, enemy) < keyOf(dealer, *next)))
                        next = &enemy;
                }
                return next;
            };
            for (Dealer const* dealer : free)
            {
                // It leaves a prison no strike kills in for one within its reach where the jailer's next strike does: a member just freed was ordered while its
                // own prison let it reach no other.
                auto const leaves = [&](Enemy const& on)
                {
                    return on.Prison && !StruckPrison(on.Among) && std::any_of(party.Enemies.begin(), party.Enemies.end(), [&](Enemy const& enemy)
                    {
                        return enemy.Prison && StruckPrison(enemy.Among) && strikable(*dealer, enemy);
                    });
                };
                if (Order const* const open = lane.OpenOrderOf(dealer->Bot); open && open->Party == party.Guid && open->Pick.Role == TargetRole::Focus)
                    if (Enemy const* const enemy = party.FindEnemy(open->Target); enemy && strikable(*dealer, *enemy) && !leaves(*enemy))
                    {
                        Enemy const* const instead = insteadOf(*dealer, *enemy);
                        shared[dealer->Bot] = instead ? instead->Guid : enemy->Guid;
                        continue;
                    }
                if (auto const share = together.find(dealer->Bot); share != together.end())
                {
                    shared[dealer->Bot] = share->second;
                    continue;
                }
                Enemy const* first = firstOf(*dealer);
                if (Enemy const* const instead = first ? insteadOf(*dealer, *first) : nullptr)
                    first = instead;
                // One that others already strike, and kill before this dealer would have walked to an alike one nobody strikes: it goes to that one now.
                if (first && !first->Prison)
                {
                    auto const strikersRate = [&](Enemy const& enemy)
                    {
                        float rate = 0.0f;
                        for (Dealer const* other : free)
                            if (auto const on = shared.find(other->Bot); on != shared.end() && on->second == enemy.Guid)
                                rate += rateOf(*other);
                        return rate;
                    };
                    if (float const rate = strikersRate(*first); rate > 0.0f)
                    {
                        Enemy const* apart = nullptr;
                        for (Enemy const& enemy : party.Enemies)
                            if (enemy.Entry == first->Entry && enemy.Rank == first->Rank && strikable(*dealer, enemy) && strikersRate(enemy) <= 0.0f
                                && (!apart || keyOf(*dealer, enemy) < keyOf(*dealer, *apart)))
                                apart = &enemy;
                        if (apart && LeavesToOthers(float(first->Health) / rate, ReachOf(*dealer, first->Guid)->WalkToStrikeYd(),
                                ReachOf(*dealer, apart->Guid)->WalkToStrikeYd(), config.RunYdPerSec))
                            first = apart;
                    }
                }
                if (first)
                    shared[dealer->Bot] = first->Guid;
            }
            float killRate = 0.0f;
            for (Dealer const* dealer : free)
                killRate += rateOf(*dealer);
            // A dealer that reaches the summoner strikes it until it is dead: it neither guards nor brings in a caster.
            auto const strikesSummoner = [&](Dealer const& dealer) { return party.Summoner && ReachOf(dealer, party.Priority) != nullptr; };
            std::size_t const maxGuards = party.Trash && party.HasPriority
                ? std::max<std::size_t>(1, std::size_t(float(free.size()) * config.MaxGuardShare)) : free.size();
            std::size_t guarding = 0;
            // A guard caster: the melee dealer with an interrupt on it keeps it, else the nearest one.
            std::vector<Enemy const*> guards;
            for (Enemy const& enemy : party.Enemies)
                if ((enemy.Kind == UnitKind::Guard && enemy.Health && !enemy.NoDamage) || NeedsGuard(party, enemy, config.CarriedGuardGapYd))
                    guards.push_back(&enemy);
            std::sort(guards.begin(), guards.end(), [](Enemy const* a, Enemy const* b) { return a->SpawnOrder < b->SpawnOrder; });
            // The casters that stand off from the tank: a first kicker each, then the second ones. A kicker on its caster keeps it, else the one
            // whose way costs the stack the least area damage goes. One that strikes a kill-first creature stays on it.
            std::size_t const maxAway = BotCasterEscort::MaxAway(free.size(), party.Summoner);
            std::size_t escorting = 0;
            for (uint8 round = 0; round < BotCasterEscort::MAX_ESCORTS; ++round)
                for (Enemy const* caster : guards)
                {
                    if (caster->Escorts <= round || escorting >= maxAway)
                        continue;
                    Dealer const* best = nullptr;
                    int bestTier = 0;
                    float bestYd = 0.0f;
                    double bestLost = 0.0;
                    for (Dealer const* dealer : free)
                    {
                        Reach const* const reach = ReachOf(*dealer, caster->Guid);
                        if (!reach || reach->BeyondHealer || dealer->Held || !dealer->Kicks || shared.count(dealer->Bot) || (strikesSummoner(*dealer) && !BotCasterEscort::LeavesSummoner(dealer->Ranged, reach->WalkToKickYd())) || taken.count(dealer->Bot) || Refused(lane, dealer->Bot, caster->Guid, now))
                            continue;
                        Order const* const open = lane.OpenOrderOf(dealer->Bot);
                        int const tier = open && open->Target == caster->Guid && open->Pick.Role == TargetRole::Escort ? 0 : 1;
                        if (!BotCasterEscort::InterruptServes(tier == 0, dealer->KickLeftMs, uint32(reach->WalkToKickYd() / config.RunYdPerSec * 1000.0f)))
                            continue;
                        double const awaySec = BotCasterEscort::AwaySec(dealer->Ranged, reach->WalkToKickYd(), config.RunYdPerSec);
                        double const lost = BotCasterEscort::Lost(rateOf(*dealer), awaySec,
                            dealer->FocusEnemies > 0.0f ? dealer->FocusEnemies : config.FocusEnemies, party.Fighting);
                        if (tier != 0 && party.FightingHealth && party.Fighting > 1 && !BotCasterEscort::Pays(BotCasterEscort::Brings(double(caster->Health),
                                double(party.FightingHealth - std::min(party.FightingHealth, caster->Health)), party.Fighting - 1, killRate, awaySec),
                            lost, caster->GuardCaster))
                            continue;
                        if (!best || std::make_tuple(tier, lost, reach->WalkToKickYd(), dealer->Bot) < std::make_tuple(bestTier, bestLost, bestYd, best->Bot))
                        {
                            best = dealer;
                            bestTier = tier;
                            bestYd = reach->WalkToKickYd();
                            bestLost = lost;
                        }
                    }
                    if (!best)
                        continue;
                    taken.insert(best->Bot);
                    give(*best, *caster, TargetRole::Escort, uint8(round + 1), 0, 0.0f);
                    ++escorting;
                }
            for (Enemy const* caster : guards)
            {
                if (guarding >= maxGuards)
                    break;
                if (caster->Escorts)
                    continue;
                // Away from the most of the pack a guard strikes little but its caster: one that walks to the tank is met there, and a ranged
                // dealer interrupts one that stands from its own place.
                if (caster->Handler.IsEmpty() && float(caster->Cleave) + config.GuardOffPackShare * float(party.Fighting) < float(party.MostCleave)
                    && !lane.HasOpen(caster->Guid, TargetRole::Guard) && (caster->Comes || std::any_of(free.begin(), free.end(), [&](Dealer const* dealer)
                    {
                        Reach const* const reach = dealer->Ranged && dealer->Kicks && dealer->KickLeftMs <= BotCasterEscort::ARRIVE_READY_MS
                            ? ReachOf(*dealer, caster->Guid) : nullptr;
                        return reach && reach->WalkToKickYd() <= 0.0f;
                    })))
                    continue;
                Dealer const* best = nullptr;
                int bestTier = 0;
                float bestYd = 0.0f;
                for (Dealer const* dealer : free)
                {
                    if (dealer->Ranged || !dealer->Kicks || strikesSummoner(*dealer) || taken.count(dealer->Bot) || shared.count(dealer->Bot) || Refused(lane, dealer->Bot, caster->Guid, now)
                        || (!caster->Handler.IsEmpty() && dealer->Bot != caster->Handler))
                        continue;
                    Reach const* const reach = ReachOf(*dealer, caster->Guid);
                    if (!reach || reach->BeyondHealer)
                        continue;
                    Order const* const open = lane.OpenOrderOf(dealer->Bot);
                    int const tier = open && open->Target == caster->Guid && open->Pick.Role == TargetRole::Guard ? 0 : 1;
                    float const yd = reach->DistanceYd + (dealer->Marked.IsEmpty() || dealer->Marked == caster->Guid ? 0.0f : config.GuardMarkedYd);
                    if (!best || tier < bestTier || (tier == bestTier && (yd < bestYd || (yd == bestYd && dealer->Bot < best->Bot))))
                    {
                        best = dealer;
                        bestTier = tier;
                        bestYd = yd;
                    }
                }
                if (!best)
                    continue;
                taken.insert(best->Bot);
                give(*best, *caster, TargetRole::Guard, 1, 0, 0.0f);
                ++guarding;
            }
            for (Enemy const* add : walking)
            {
                float const seconds = std::max(add->EtaSec - BotTurn::LengthSec(), config.MinSec);
                float const need = float(add->Health) / seconds * config.Margin;
                // Candidates: the dealers on it now, then ranged that reach it from their spot (nearest first), then the
                // nearest others.
                struct Candidate { Dealer const* D; int Tier; float Yd; float WalkSec; };
                std::vector<Candidate> candidates;
                for (Dealer const* dealer : free)
                {
                    if (taken.count(dealer->Bot) || shared.count(dealer->Bot) || Refused(lane, dealer->Bot, add->Guid, now))
                        continue;
                    Reach const* const reach = ReachOf(*dealer, add->Guid);
                    if (!reach)
                        continue;
                    Order const* const open = lane.OpenOrderOf(dealer->Bot);
                    int const tier = open && open->Target == add->Guid && open->Pick.Role == TargetRole::Add ? 0
                        : dealer->Ranged && reach->FromSpot ? 1 : 2;
                    candidates.push_back({ dealer, tier, reach->DistanceYd, reach->WalkToStrikeYd() / config.RunYdPerSec });
                }
                std::sort(candidates.begin(), candidates.end(), [](Candidate const& a, Candidate const& b)
                {
                    return a.Tier != b.Tier ? a.Tier < b.Tier : a.Yd != b.Yd ? a.Yd < b.Yd : a.D->Bot < b.D->Bot;
                });
                float sum = 0.0f;
                uint8 share = 0;
                for (Candidate const& candidate : candidates)
                {
                    if (share >= maxPerAdd || (share > 0 && sum >= need))
                        break;
                    taken.insert(candidate.D->Bot);
                    // It strikes for what its walk leaves of the time.
                    sum += rateOf(*candidate.D) * std::max(seconds - candidate.WalkSec, 0.0f) / seconds;
                    give(*candidate.D, *add, TargetRole::Add, ++share, uint32(need), add->EtaSec);
                }
            }

            Enemy const* held = nullptr;
            for (Enemy const& enemy : party.Enemies)
                if (enemy.NoDamage && enemy.Health)
                    held = &enemy;
            uint8 focusShare = 0;
            Enemy const* const splitFocus = meleeFocus ? meleeFocus : focus;
            std::vector<Enemy const*> const split = splitFocus ? SplitBosses(party, *splitFocus, config.BossSplitGapYd) : std::vector<Enemy const*>();
            if (!split.empty())
            {
                // The dealers split between the bosses by rate, each boss's share its part of their health left.
                std::vector<Dealer const*> pool;
                for (Dealer const* dealer : free)
                    if (!taken.count(dealer->Bot) && !shared.count(dealer->Bot) && (!meleeFocus || meleeStays(*dealer)))
                        pool.push_back(dealer);
                auto const weight = [&](Dealer const& dealer) { float const rate = rateOf(dealer); return rate > 0.0f ? rate : 1.0f; };
                float healthSum = 0.0f;
                for (Enemy const* boss : split)
                    healthSum += float(boss->Health);
                float rateSum = 0.0f;
                for (Dealer const* dealer : pool)
                    rateSum += weight(*dealer);
                std::vector<float> want(split.size(), 0.0f);
                std::vector<float> load(split.size(), 0.0f);
                for (std::size_t i = 0; i < split.size(); ++i)
                    want[i] = healthSum > 0.0f ? rateSum * float(split[i]->Health) / healthSum : 0.0f;
                std::vector<int> on(pool.size(), -1);
                // A dealer whose open focus order is on one of the bosses keeps it.
                for (std::size_t d = 0; d < pool.size(); ++d)
                    if (Order const* const open = lane.OpenOrderOf(pool[d]->Bot); open && open->Pick.Role == TargetRole::Focus && open->Party == party.Guid)
                        for (std::size_t i = 0; i < split.size(); ++i)
                            if (split[i]->Guid == open->Target && !Refused(lane, pool[d]->Bot, split[i]->Guid, now))
                            {
                                on[d] = int(i);
                                load[i] += weight(*pool[d]);
                            }
                // The others, the fastest first, to the boss furthest under its share.
                std::vector<std::size_t> pending;
                for (std::size_t d = 0; d < pool.size(); ++d)
                    if (on[d] < 0)
                        pending.push_back(d);
                std::sort(pending.begin(), pending.end(), [&](std::size_t a, std::size_t b)
                {
                    return weight(*pool[a]) != weight(*pool[b]) ? weight(*pool[a]) > weight(*pool[b]) : pool[a]->Bot < pool[b]->Bot;
                });
                for (std::size_t const d : pending)
                {
                    int best = -1;
                    for (std::size_t i = 0; i < split.size(); ++i)
                        if (!Refused(lane, pool[d]->Bot, split[i]->Guid, now) && (best < 0 || want[i] - load[i] > want[best] - load[best]))
                            best = int(i);
                    if (best < 0)
                        continue;
                    on[d] = best;
                    load[best] += weight(*pool[d]);
                }
                // A boss over its share by more than the tolerance gives the dealer that best closes the gap to the boss
                // furthest under its share.
                float const tolerance = config.BossSplitTolerance * rateSum;
                for (std::size_t moves = 0; moves < pool.size(); ++moves)
                {
                    std::size_t over = 0;
                    std::size_t under = 0;
                    for (std::size_t i = 1; i < split.size(); ++i)
                    {
                        if (load[i] - want[i] > load[over] - want[over])
                            over = i;
                        if (want[i] - load[i] > want[under] - load[under])
                            under = i;
                    }
                    float const surplus = load[over] - want[over];
                    float const deficit = want[under] - load[under];
                    if (over == under || surplus <= tolerance || deficit <= tolerance)
                        break;
                    int pick = -1;
                    float pickGap = 0.0f;
                    for (std::size_t d = 0; d < pool.size(); ++d)
                    {
                        if (on[d] != int(over) || Refused(lane, pool[d]->Bot, split[under]->Guid, now))
                            continue;
                        float const rate = weight(*pool[d]);
                        if (rate >= surplus + deficit)
                            continue;
                        float const gap = std::max(std::fabs(surplus - rate), std::fabs(deficit - rate));
                        if (pick < 0 || gap < pickGap)
                        {
                            pick = int(d);
                            pickGap = gap;
                        }
                    }
                    if (pick < 0)
                        break;
                    load[over] -= weight(*pool[pick]);
                    load[under] += weight(*pool[pick]);
                    on[pick] = int(under);
                }
                for (std::size_t d = 0; d < pool.size(); ++d)
                {
                    taken.insert(pool[d]->Bot);
                    if (on[d] >= 0)
                        give(*pool[d], *split[on[d]], TargetRole::Focus, ++focusShare, 0, 0.0f);
                }
            }
            // The enemy a member takes: the focus when it reaches it; on trash the first creature by rank it reaches.
            std::vector<Enemy const*> ranked;
            std::vector<Enemy const*> const carried = CarriedOf(party);
            if (party.Trash)
            {
                for (Enemy const& enemy : party.Enemies)
                    if (enemy.Kind == UnitKind::Priority && !enemy.NoDamage && enemy.Health)
                        ranked.push_back(&enemy);
                std::sort(ranked.begin(), ranked.end(), [](Enemy const* a, Enemy const* b)
                {
                    return a->Rank != b->Rank ? a->Rank < b->Rank : a->SpawnOrder < b->SpawnOrder;
                });
            }
            // The dealers strike a carried creature that outlives the cleave before the boss \a wanted. Once one that reaches the boss was sent
            // they stay on it: its loss of health is theirs from then on.
            auto const beforeBoss = [&](Enemy const& enemy, Enemy const& wanted)
            {
                if (wanted.Kind != UnitKind::Boss || !enemy.HurtsParty)
                    return false;
                return OutlivesCleave(enemy, config.CarriedLongSec, config.CarriedWatchSec) || std::any_of(free.begin(), free.end(), [&](Dealer const* dealer)
                {
                    Order const* const open = lane.OpenOrderOf(dealer->Bot);
                    return open && open->Target == enemy.Guid && open->Party == party.Guid && open->Pick.Role == TargetRole::Focus && ReachOf(*dealer, wanted.Guid);
                });
            };
            auto const targetOf = [&](Dealer const& dealer, Enemy const* wanted) -> Enemy const*
            {
                if (auto const share = shared.find(dealer.Bot); share != shared.end())
                    return party.FindEnemy(share->second);
                auto const open = [&](Enemy const& enemy) { return ReachOf(dealer, enemy.Guid) && !Refused(lane, dealer.Bot, enemy.Guid, now); };
                if (!party.Trash)
                {
                    if (wanted && dealer.Role == MemberRole::Dealer)
                        for (Enemy const* enemy : carried)
                            if (beforeBoss(*enemy, *wanted) && open(*enemy))
                                return enemy;
                    if (wanted && open(*wanted))
                        return wanted;
                    if (dealer.Role == MemberRole::Dealer && (!wanted || wanted->Kind != UnitKind::Priority))
                        for (Enemy const* enemy : carried)
                            if (open(*enemy))
                                return enemy;
                    return nullptr;
                }
                Enemy const* first = nullptr;
                for (Enemy const* enemy : ranked)
                    // The tank strikes a kill-first creature from its place alone.
                    if (open(*enemy) && !leftToArea(dealer, *enemy) && (dealer.Role != MemberRole::Tank || !enemy->KillFirst || ReachOf(dealer, enemy->Guid)->FromSpot))
                    {
                        first = enemy;
                        break;
                    }
                // Its own strike order comes before the stand's priority enemy.
                if (!dealer.Strikes.IsEmpty() && (!first || first->Guid == party.Priority || first->Rank >= STRIKE_ORDER_RANK))
                    if (Enemy const* const own = party.FindEnemy(dealer.Strikes); own && own->Health && !own->NoDamage && open(*own))
                        first = own;
                return first;
            };
            for (Dealer const* dealer : free)
            {
                if (taken.count(dealer->Bot))
                    continue;
                Enemy const* const own = targetOf(*dealer, meleeStays(*dealer) ? meleeFocus : focus);
                if (own)
                    give(*dealer, *own, TargetRole::Focus, ++focusShare, 0, 0.0f);
                else if (!focus && held)
                    give(*dealer, *held, TargetRole::Hold, 0, 0, 0.0f);
            }
            // Healers damage only the focus (among split bosses, the one with the most health left); a tank is moved onto
            // it only while it is a priority add (the phase's add whose kill ends the phase) and the tank holds no other
            // enemy on itself.
            Enemy const* healerFocus = focus;
            for (Enemy const* boss : meleeFocus ? std::vector<Enemy const*>() : split)
                if (boss->Health > healerFocus->Health)
                    healerFocus = boss;
            for (Dealer const* member : others)
            {
                if (party.Trash && member->Role == MemberRole::Healer)
                    continue;
                if (member->Role == MemberRole::Tank)
                {
                    Enemy const* const own = targetOf(*member, focus);
                    if (!own || own->Kind != UnitKind::Priority || (!member->Tanking.IsEmpty() && member->Tanking != own->Guid))
                        continue;
                    give(*member, *own, TargetRole::Focus, ++focusShare, 0, 0.0f);
                    continue;
                }
                if (!healerFocus || !ReachOf(*member, healerFocus->Guid) || Refused(lane, member->Bot, healerFocus->Guid, now))
                    continue;
                give(*member, *healerFocus, TargetRole::Focus, ++focusShare, 0, 0.0f);
            }
        }
        return plan;
    }

    HealthCurve ProjectHealth(HealthCurveInput const& input, HealthCurveConfig const& config)
    {
        HealthCurve curve;
        uint32 const steps = uint32(std::clamp(input.HorizonSec, 0.0f, 600.0f));
        std::vector<float> events = input.EventSec;
        std::sort(events.begin(), events.end());
        std::vector<float> taken(steps, 0.0f);
        std::vector<float> sustained(steps, 0.0f);
        std::vector<float> capacity(steps, 0.0f);
        float health = input.RaidHealthPct;
        uint32 stacks = 0;
        float dotUntil = 0.0f;
        std::size_t next = 0;
        curve.LowestHealthPct = health;
        for (uint32 i = 0; i < steps; ++i)
        {
            float const t = float(i);
            float burst = 0.0f;
            while (next < events.size() && events[next] < t + 1.0f)
            {
                if (events[next] >= dotUntil)
                    stacks = 0;
                burst += input.BurstPct;
                stacks = std::min(stacks + 1, std::max(input.DotMaxStacks, 1u));
                dotUntil = events[next] + input.DotSec;
                ++next;
            }
            if (t >= dotUntil)
                stacks = 0;
            curve.MaxStacks = std::max(curve.MaxStacks, stacks);
            float const dot = input.DotTickSec > 0.0f ? float(stacks) * input.DotPctPerTick / input.DotTickSec : 0.0f;
            sustained[i] = input.BaseTakenPctPerSec + dot;
            taken[i] = sustained[i] + burst;
            float cap = input.HealPctPerSec * (t < input.ManaSec ? 1.0f : input.ManaOutShare);
            for (auto const& [from, to] : input.CooldownSec)
                if (t >= from && t < to)
                    cap += input.HealPctPerSec * input.CooldownBoost;
            capacity[i] = cap;
            if (!curve.ManaOutSec && t >= input.ManaSec)
                curve.ManaOutSec = t;
            health = std::min(100.0f, health - taken[i] + std::min(cap, 100.0f - health + taken[i]));
            if (health < curve.LowestHealthPct)
            {
                curve.LowestHealthPct = health;
                curve.LowestAtSec = t + 1.0f;
            }
        }
        uint32 const window = std::max(1u, uint32(config.WindowSec));
        for (uint32 i = 0; i < steps; ++i)
        {
            uint32 const end = std::min(steps, i + window);
            float sumTaken = 0.0f, sumSustained = 0.0f, sumCapacity = 0.0f;
            for (uint32 j = i; j < end; ++j)
            {
                sumTaken += taken[j];
                sumSustained += sustained[j];
                sumCapacity += capacity[j];
            }
            float const n = float(end - i);
            if (sumTaken / n > curve.PeakTakenPctPerSec)
            {
                curve.PeakTakenPctPerSec = sumTaken / n;
                curve.PeakAtSec = float(i);
                curve.CapacityAtPeakPctPerSec = sumCapacity / n;
                curve.SustainedAtPeakPctPerSec = sumSustained / n;
            }
            if (sumCapacity < sumSustained * config.SustainMargin)
                curve.SustainOk = false;
        }
        curve.LowestMemberPct = curve.LowestHealthPct - input.SpreadPct;
        curve.FloorOk = curve.LowestMemberPct >= config.FloorPct;
        return curve;
    }

    StrategyVerdict ChooseStrategy(StrategyInput const& in, StrategyConfig const& config)
    {
        StrategyInput input = in;
        if (input.RaidRatePerSec <= 0.0f)
        {
            float const weight = std::clamp(input.MeasuredWeight, 0.0f, 1.0f);
            input.RaidRatePerSec = input.MeasuredRatePerSec > 0.0f
                ? weight * input.MeasuredRatePerSec + (1.0f - weight) * input.PriorRatePerSec : input.PriorRatePerSec;
        }
        StrategyVerdict verdict;
        if (input.RaidRatePerSec <= 0.0f || input.WorkLeft <= 0.0)
        {
            verdict.Why = "no_rate";
            return verdict;
        }
        verdict.KillSec = float(input.WorkLeft / double(input.RaidRatePerSec));
        verdict.RiteRatePerSec = input.WaveEverySec > 0.0f ? float(input.AddsPerWave) / input.WaveEverySec : 0.0f;
        float const gainPerSec = input.EnergyPerSec + input.EnergyPerAdd * verdict.RiteRatePerSec;
        float const room = input.MaxEnergy - input.Energy - input.EnergyPerAdd * float(input.AddsWalking);
        verdict.RageSec = input.MaxEnergy <= 0.0f ? config.MaxKillSec : room <= 0.0f ? 0.0f
            : gainPerSec > 0.0f ? room / gainPerSec : config.MaxKillSec;
        verdict.MarginSec = verdict.RageSec - verdict.KillSec * (1.0f + config.KillMargin);
        float const waves = input.WaveEverySec > 0.0f ? float(uint32(verdict.KillSec / input.WaveEverySec)) : 0.0f;
        verdict.Arrivals = float(input.AddsWalking) + waves * float(input.AddsPerWave);
        verdict.EnergyAtKill = input.Energy + input.EnergyPerSec * verdict.KillSec + input.EnergyPerAdd * verdict.Arrivals;
        float const horizon = std::min(verdict.KillSec, config.MaxKillSec);
        input.BossCurve.HorizonSec = horizon;
        input.SplitCurve.HorizonSec = horizon;
        verdict.BossCurve = ProjectHealth(input.BossCurve, config.Curve);
        verdict.SplitCurve = ProjectHealth(input.SplitCurve, config.Curve);
        verdict.CurveGates = config.GateOnHealing;
        verdict.HealOk = input.TakenPerSec <= 0.0f || input.HealPerSec >= input.TakenPerSec * config.HealMargin;
        if (verdict.KillSec > config.MaxKillSec)
            verdict.Why = "kill_too_far";
        else if (verdict.MarginSec < 0.0f)
            verdict.Why = "rage_before_kill";
        else if (!verdict.HealOk)
            verdict.Why = "healing_short";
        else if (config.GateOnHealing && !verdict.BossCurve.SustainOk)
            verdict.Why = "healing";
        else if (config.GateOnHealing && !verdict.BossCurve.FloorOk)
            verdict.Why = "health_floor";
        else
        {
            verdict.BossThrough = true;
            verdict.Why = "affordable";
        }
        return verdict;
    }

    bool KeepStrategy(bool known, bool current, StrategyVerdict const& verdict, float fightSec, float measuredWeight,
        HysteresisConfig const& config, char const*& why)
    {
        why = verdict.Why;
        if (!known || current == verdict.BossThrough)
            return verdict.BossThrough;
        if (fightSec < config.SettleSec && measuredWeight < config.SettleWeight)
        {
            why = "settling";
            return current;
        }
        if (current)
        {
            // Off boss-through: a failed health test at once, the margin only once it is clearly gone.
            bool const healthFailed = !verdict.HealOk
                || (verdict.CurveGates && (!verdict.BossCurve.SustainOk || !verdict.BossCurve.FloorOk));
            if (healthFailed || verdict.MarginSec < -config.SwitchMarginSec || verdict.KillSec <= 0.0f)
                return false;
            why = "hold_margin";
            return true;
        }
        if (verdict.MarginSec > config.SwitchMarginSec)
            return true;
        why = "hold_margin";
        return false;
    }
}
