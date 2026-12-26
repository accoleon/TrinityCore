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
#include "BotPriorityEnemy.h"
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
            && enemy.OwnPerSec >= 0.0f && float(enemy.Health) > longSec * enemy.OwnPerSec;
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
    }

    float CastHarmPct(Enemy const& enemy, float liveSec)
    {
        if (enemy.CastLossPct <= 0.0f || enemy.CastPeriodSec <= 0.0f)
            return 0.0f;
        constexpr float Spread[] = { 0.7f, 0.85f, 1.0f, 1.15f, 1.3f };
        float casts = 0.0f;
        for (float const spread : Spread)
            if (float const live = liveSec * spread; live >= enemy.NextCastSec)
                casts += std::min(1.0f + std::floor((live - enemy.NextCastSec) / enemy.CastPeriodSec), float(std::max(enemy.CastMaxStacks, 1u)));
        return enemy.CastLossPct * casts / float(std::size(Spread));
    }

    bool WorthWalk(Enemy const& enemy, float walkSec, float killSec, float waitSec, float arrivalSec, uint32 fighting, float partyShare,
        bool burst, Config const& config)
    {
        float const onTarget = std::min(config.FocusEnemies / float(std::max(fighting, 1u)), 1.0f);
        float const awaySec = 2.0f * walkSec + (burst ? killSec * (1.0f - onTarget) : 0.0f);
        float const lostSec = arrivalSec >= 0.0f ? std::min(awaySec, arrivalSec) : awaySec;
        float const lossPct = lostSec * config.FightLossPctPerEnemySec * float(std::max(fighting, 1u)) * partyShare;
        return CastHarmPct(enemy, walkSec + killSec) + lossPct
            < CastHarmPct(enemy, waitSec + std::min(walkSec, config.StackWalkSec) + killSec);
    }

    double BurnCost(std::vector<Burner> const& burners, std::vector<BurnHand> const& hands, std::vector<int> const& on, Config const& config)
    {
        std::size_t const count = burners.size();
        double const longestSec = double(config.AwayWaitSec);
        // When each hand is free again, and the burner it stands at then.
        std::vector<double> freeSec(hands.size(), 0.0);
        std::vector<int> at(on);
        std::vector<double> deadSec(count, -1.0);
        double cost = 0.0;
        for (std::size_t b = 0; b < count; ++b)
        {
            // The hands on it in the order they arrive: it dies once their damage since then and the area damage reach its health.
            std::vector<std::pair<double, double>> strikes;
            for (std::size_t h = 0; h < hands.size(); ++h)
                if (on[h] == int(b))
                    strikes.emplace_back(double(std::max(0.0f, hands[h].WalkSec[b])) + (hands[h].On == int(b) ? 0.0 : double(config.ShareReactSec)), hands[h].PerSec);
            if (strikes.empty())
                continue;
            std::sort(strikes.begin(), strikes.end());
            double left = burners[b].Health, perSec = burners[b].AreaPerSec, sec = 0.0;
            for (auto const& [arriveSec, rate] : strikes)
            {
                if (left <= perSec * (arriveSec - sec))
                    break;
                left -= perSec * (arriveSec - sec);
                sec = arriveSec;
                perSec += rate;
            }
            deadSec[b] = std::min(longestSec, perSec > 0.0 ? sec + left / perSec : longestSec);
            for (std::size_t h = 0; h < hands.size(); ++h)
                if (on[h] == int(b))
                    freeSec[h] = deadSec[b];
        }
        // Those nobody was sent to, each by the hand that has one dead first, unless the area damage is sooner.
        for (;;)
        {
            int next = -1, by = -1;
            double nextSec = 0.0;
            for (std::size_t b = 0; b < count; ++b)
            {
                if (deadSec[b] >= 0.0)
                    continue;
                double sec = burners[b].AreaPerSec > 0.0 ? std::min(longestSec, burners[b].Health / burners[b].AreaPerSec) : longestSec;
                int hand = -1;
                for (std::size_t h = 0; h < hands.size(); ++h)
                {
                    if (at[h] < 0 || hands[h].WalkSec[b] < 0.0f || hands[h].PerSec <= 0.0)
                        continue;
                    Burner const& from = burners[std::size_t(at[h])];
                    double const walkSec = hands[h].WalkSec[b] <= 0.0f ? 0.0 : double(std::hypot(burners[b].X - from.X, burners[b].Y - from.Y) / config.RunYdPerSec);
                    double const done = freeSec[h] + walkSec + double(config.ShareReactSec) + burners[b].Health / hands[h].PerSec;
                    if (done < sec)
                    {
                        sec = done;
                        hand = int(h);
                    }
                }
                if (next < 0 || sec < nextSec)
                {
                    next = int(b);
                    nextSec = sec;
                    by = hand;
                }
            }
            if (next < 0)
                break;
            deadSec[std::size_t(next)] = nextSec;
            if (by >= 0)
            {
                freeSec[std::size_t(by)] = nextSec;
                at[std::size_t(by)] = next;
            }
        }
        for (std::size_t b = 0; b < count; ++b)
            cost += burners[b].BurnPctPerSec * deadSec[b];
        for (std::size_t h = 0; h < hands.size(); ++h)
            if (on[h] >= 0)
                cost += hands[h].LossPctPerSec * (freeSec[h] + double(std::max(0.0f, hands[h].WalkSec[std::size_t(on[h])])));
        return cost;
    }

    std::vector<int> ShareBurners(std::vector<Burner> const& burners, std::vector<BurnHand> const& hands, Config const& config)
    {
        std::vector<int> on;
        for (BurnHand const& hand : hands)
            on.push_back(hand.On);
        if (burners.empty())
            return on;
        // The change of one hand that saves the most, until none saves anything.
        double cost = BurnCost(burners, hands, on, config);
        for (std::size_t turn = 0; turn < hands.size() * (burners.size() + 1); ++turn)
        {
            std::size_t bestHand = hands.size();
            int bestOn = -1;
            double bestCost = cost - 1e-6;
            for (std::size_t h = 0; h < hands.size(); ++h)
            {
                if (hands[h].On >= 0 || hands[h].PerSec <= 0.0)
                    continue;
                int const before = on[h];
                for (int b = -1; b < int(burners.size()); ++b)
                {
                    if (b == before || (b >= 0 && hands[h].WalkSec[std::size_t(b)] < 0.0f))
                        continue;
                    on[h] = b;
                    if (double const changed = BurnCost(burners, hands, on, config); changed < bestCost)
                    {
                        bestCost = changed;
                        bestHand = h;
                        bestOn = b;
                    }
                }
                on[h] = before;
            }
            if (bestHand == hands.size())
                break;
            on[bestHand] = bestOn;
            cost = bestCost;
        }
        return on;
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
            if (focus && focus->Kind == UnitKind::Priority && !party.AddShield)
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
            // A kill-first creature beside the stand's priority enemy: the fewest dealers that have it dead before its cast with the
            // area damage. A dealer sent to one strikes it until it is dead: the estimates cross the line both ways while it lives. The
            // first joins while a life `CAST_LIFE_SPREAD` times as long as counted would see the cast end, more only when those on it
            // would not have it dead before the cast. One that `Weakens` the party gets all it needs at once.
            std::map<ObjectGuid, ObjectGuid> shared;
            for (Dealer const* dealer : free)
                if (Order const* const open = lane.OpenOrderOf(dealer->Bot); open && open->Party == party.Guid && open->Pick.Role == TargetRole::Focus)
                    if (Enemy const* const enemy = party.FindEnemy(open->Target); enemy && party.Trash && enemy->Kind == UnitKind::Priority
                        && (enemy->DueSec > 0.0f || Burns(*enemy)) && !enemy->NoDamage && enemy->Health && ReachOf(*dealer, enemy->Guid)
                        && !Refused(lane, dealer->Bot, enemy->Guid, now))
                        shared[dealer->Bot] = enemy->Guid;
            float killRate = 0.0f;
            for (Dealer const* dealer : free)
                killRate += rateOf(*dealer);
            float const strikes = std::min(config.FocusEnemies / float(std::max(party.Fighting, 1u)), 1.0f);
            // While the party bursts on its gather a creature away from the stack is left to a ranged dealer that strikes it from its place, until
            // a cast of it that lowers the maximum health has landed on a member: that dealer alone does not have it dead in time.
            auto const meleeKept = [&](Dealer const& dealer, Enemy const& enemy)
            {
                return party.Trash && party.Burst && enemy.Away && !enemy.MemberStacks && !dealer.Ranged && std::any_of(free.begin(), free.end(), [&](Dealer const* other)
                {
                    Reach const* const reach = other->Ranged ? ReachOf(*other, enemy.Guid) : nullptr;
                    return reach && !other->Held && !Refused(lane, other->Bot, enemy.Guid, now);
                });
            };
            // The damage a second a dealer moves to the enemy it is sent to.
            auto const moved = [&](Dealer const& dealer)
            {
                float const enemies = dealer.FocusEnemies > 0.0f ? dealer.FocusEnemies : config.FocusEnemies;
                return double(rateOf(dealer) * std::min(enemies / float(std::max(party.Fighting, 1u)), 1.0f));
            };
            // A dealer that reaches the summoner strikes it until it is dead: it neither guards nor brings in a caster.
            auto const strikesSummoner = [&](Dealer const& dealer) { return party.Summoner && ReachOf(dealer, party.Priority) != nullptr; };
            // In the order of their rank: where the dealers do not suffice for all, the member a strike meets goes first.
            std::vector<Enemy const*> byRank;
            for (Enemy const& enemy : party.Enemies)
                byRank.push_back(&enemy);
            std::stable_sort(byRank.begin(), byRank.end(), [](Enemy const* a, Enemy const* b) { return a->Rank < b->Rank; });
            for (Enemy const* const next : byRank)
            {
                Enemy const& enemy = *next;
                if (!party.Trash || enemy.Kind != UnitKind::Priority || enemy.DueSec <= 0.0f || enemy.NoDamage || !enemy.Health)
                    continue;
                struct Candidate { Dealer const* D; double Rate; float WalkSec; };
                double ordered = 0.0, seen = 0.0;       // the damage of the dealers on it, and what of it shows in its loss
                uint32 strikersOn = 0;
                bool const weakens = Weakens(enemy);
                std::vector<Candidate> candidates;
                std::vector<Candidate> unpaid;          // those whose walk costs the party more than the casts it saves
                for (Dealer const* dealer : free)
                {
                    double const rate = moved(*dealer);
                    if (auto const share = shared.find(dealer->Bot); share != shared.end())
                    {
                        Order const* const open = lane.OpenOrderOf(dealer->Bot);
                        if (share->second != enemy.Guid || !open)
                            continue;
                        ordered += rate;
                        ++strikersOn;
                        seen += rate * BotPriorityEnemy::Seen(double(After(now, open->IssuedMs) ? now - open->IssuedMs : 0u) / 1000.0 - double(config.ShareReactSec));
                        continue;
                    }
                    Reach const* const reach = ReachOf(*dealer, enemy.Guid);
                    if (!reach || Refused(lane, dealer->Bot, enemy.Guid, now))
                        continue;
                    // Away from the stack a dealer walks when it is there before the stack and the casts take more health than its walk.
                    bool const walks = enemy.Away && !reach->FromSpot;
                    float const walkSec = walks ? reach->WalkToStrikeYd() / config.RunYdPerSec : 0.0f;
                    bool const comes = enemy.StackArrivalSec >= 0.0f;
                    bool const pays = !walks || (!meleeKept(*dealer, enemy) && killRate > 0.0f && !(comes && enemy.StackArrivalSec <= walkSec)
                        && WorthWalk(enemy, walkSec, float(enemy.Health) / (killRate * strikes), comes ? enemy.StackArrivalSec : config.AwayWaitSec,
                            enemy.StackArrivalSec, party.Fighting, rateOf(*dealer) / killRate, party.Burst, config));
                    (pays ? candidates : unpaid).push_back({ dealer, rate, walkSec });
                }
                // Its summoner takes it along before the cast ends: the dealers stay on that one for as long as this holds.
                if (weakens && BotPriorityEnemy::GoesWithSummoner(enemy.GoneSec, enemy.DueSec))
                    continue;
                // What a dealer that returned has dealt stays in the enemy's smoothed loss for a while.
                for (Order const& order : lane.Orders())
                    if (order.Target == enemy.Guid && order.Party == party.Guid && !IsOpen(order.State) && order.Pick.Damage && !After(order.StateMs, now))
                        if (Dealer const* const dealer = party.FindDealer(order.Bot); dealer && dealer->Role == MemberRole::Dealer)
                            seen += moved(*dealer) * BotPriorityEnemy::Seen(double(order.StateMs - order.IssuedMs) / 1000.0 - double(config.ShareReactSec))
                                * BotPriorityEnemy::Fades(double(now - order.StateMs) / 1000.0);
                double const trust = enemy.Away ? 1.0 : BotPriorityEnemy::OwnTrust(double(enemy.WatchedSec));
                // The area damage on it over the next \a seconds. Away from the stack that is its own loss until the tank has the stack there.
                auto const areaOver = [&](double seconds)
                {
                    double const stackPerSec = double(enemy.AreaPerSec), ownPerSec = double(enemy.OwnPerSec);
                    if (!enemy.Away)
                        return BotPriorityEnemy::AreaOn(stackPerSec, ownPerSec, seen, trust);
                    double const with = enemy.StackArrivalSec >= 0.0f ? std::max(0.0, seconds - double(enemy.StackArrivalSec)) / seconds : 0.0;
                    double const alone = ownPerSec < 0.0 ? 0.0 : std::max(0.0, ownPerSec - seen);
                    return alone * (1.0 - with) + stackPerSec * with;
                };
                // The casts end one period apart: the first of them that all of them together beat, if only just.
                for (uint32 cast = 0; cast < BotPriorityEnemy::CASTS_AHEAD; ++cast)
                {
                    double const endsSec = double(enemy.DueSec + float(cast) * enemy.CastPeriodSec);
                    double const spread = ordered > 0.0 ? 1.0 : double(BotPriorityEnemy::CAST_LIFE_SPREAD);
                    double const joinSec = std::max(endsSec / spread - config.ShareReactSec, endsSec / double(BotPriorityEnemy::JOIN_LIFE_SPREAD));
                    double const lastNeed = BotPriorityEnemy::Missing(double(enemy.Health), areaOver(endsSec), endsSec);
                    std::vector<BotPriorityEnemy::Striker> strikers;
                    double together = ordered;
                    for (Candidate const& candidate : candidates)
                    {
                        strikers.push_back({ candidate.Rate * std::max(0.0, joinSec - double(candidate.WalkSec)) / joinSec, candidate.D->Turn });
                        together += strikers.back().PerSec;
                    }
                    if (together < lastNeed && cast + 1 < BotPriorityEnemy::CASTS_AHEAD)
                        continue;
                    double const area = areaOver(joinSec);
                    double const missing = BotPriorityEnemy::Missing(double(enemy.Health), area, joinSec) - ordered;
                    // One goes at once, the others when the creature's own loss says how much is missing.
                    std::size_t most = enemy.WatchedSec >= float(BotPriorityEnemy::OWN_LOSS_FROM_SEC) ? candidates.size() : ordered > 0.0 ? 0 : 1;
                    if (weakens)
                    {
                        std::size_t const cap = BotPriorityEnemy::MostTurning(free.size());
                        most = cap - std::min<std::size_t>(cap, strikersOn);
                    }
                    std::size_t sent = 0;
                    for (std::size_t const i : BotPriorityEnemy::Send(strikers, missing))
                    {
                        // It is dead before one more dealer has walked there and struck it: that one stays on the priority enemy.
                        if (sent >= most || (ordered > 0.0 && double(enemy.Health) <= (area + ordered + candidates[i].Rate)
                            * (double(candidates[i].WalkSec + config.ShareReactSec) + BotPriorityEnemy::VISIT_SEC)))
                            continue;
                        if (candidates[i].WalkSec > config.FarWalkSec && strikersOn >= config.FarStrikers)
                            continue;
                        ++strikersOn;
                        shared[candidates[i].D->Bot] = enemy.Guid;
                        ++sent;
                    }
                    break;
                }
                // The damage that reaches it does not have it dead before its next cast, or the members carry too much of it: somebody goes
                // whatever the walk costs, the first by its turn, then the shortest walk.
                if (weakens && !strikersOn && (enemy.MemberStacks >= BotPriorityEnemy::STACKS_URGENT
                    || BotPriorityEnemy::Missing(double(enemy.Health), areaOver(double(enemy.DueSec)), double(enemy.DueSec)) > 0.0))
                {
                    std::vector<Candidate> const& pool = candidates.empty() ? unpaid : candidates;
                    auto const first = std::min_element(pool.begin(), pool.end(), [](Candidate const& a, Candidate const& b)
                    {
                        return std::make_tuple(a.D->Turn, a.WalkSec, a.D->Bot) < std::make_tuple(b.D->Turn, b.WalkSec, b.D->Bot);
                    });
                    if (first != pool.end())
                        shared[first->D->Bot] = enemy.Guid;
                }
            }
            // The creatures that strike the whole party for as long as they live, shared out among the dealers no other kill-first creature has.
            std::vector<Enemy const*> burning;
            for (Enemy const* enemy : byRank)
                if (party.Trash && Burns(*enemy) && !enemy->NoDamage && enemy->Health)
                    burning.push_back(enemy);
            if (!burning.empty())
            {
                std::vector<Burner> burners;
                for (Enemy const* enemy : burning)
                    burners.push_back({ double(enemy->Health), double(enemy->AreaPerSec), double(enemy->BurnPctPerSec), enemy->X, enemy->Y });
                // The rest of the fight: the area damage in a dealer's measured rate fell on these.
                std::size_t const rest = party.Fighting > burning.size() ? party.Fighting - burning.size() : 0;
                double largest = 0.0;
                for (Burner const& burner : burners)
                    largest = std::max(largest, burner.Health);
                std::vector<Dealer const*> who;
                std::vector<BurnHand> hands;
                for (Dealer const* dealer : free)
                {
                    BurnHand hand;
                    if (auto const share = shared.find(dealer->Bot); share != shared.end())
                    {
                        auto const on = std::find_if(burning.begin(), burning.end(), [&](Enemy const* enemy) { return enemy->Guid == share->second; });
                        if (on == burning.end())
                            continue;
                        hand.On = int(on - burning.begin());
                    }
                    float const enemies = dealer->FocusEnemies > 0.0f ? dealer->FocusEnemies : config.FocusEnemies;
                    hand.PerSec = killRate > 0.0f ? double(rateOf(*dealer)) * std::min(double(enemies) / double(std::max<std::size_t>(rest, 1)), 1.0) : largest / double(config.BurnerKillSec);
                    hand.LossPctPerSec = double(config.FightLossPctPerEnemySec) * double(rest) * (killRate > 0.0f ? double(rateOf(*dealer) / killRate) : 1.0 / double(free.size()));
                    for (Enemy const* enemy : burning)
                    {
                        Reach const* const reach = ReachOf(*dealer, enemy->Guid);
                        hand.WalkSec.push_back(!reach || Refused(lane, dealer->Bot, enemy->Guid, now) ? -1.0f : reach->WalkToStrikeYd() / config.RunYdPerSec);
                    }
                    who.push_back(dealer);
                    hands.push_back(std::move(hand));
                }
                for (Dealer const* member : others)
                {
                    if (member->Role != MemberRole::Tank)
                        continue;
                    BurnHand hand;
                    if (Order const* const open = lane.OpenOrderOf(member->Bot); open && open->Party == party.Guid)
                    {
                        auto const on = std::find_if(burning.begin(), burning.end(), [&](Enemy const* enemy) { return enemy->Guid == open->Target; });
                        if (on != burning.end() && ReachOf(*member, open->Target))
                            hand.On = int(on - burning.begin());
                    }
                    hand.PerSec = member->RatePerSec;
                    hand.LossPctPerSec = double(config.FightLossPctPerEnemySec) * double(rest) * (killRate > 0.0f ? double(member->RatePerSec / killRate) : 0.0);
                    for (Enemy const* enemy : burning)
                    {
                        Reach const* const reach = ReachOf(*member, enemy->Guid);
                        hand.WalkSec.push_back(!reach || member->Held || !TankBurns(rest, reach->WalkToStrikeYd(), config) || Refused(lane, member->Bot, enemy->Guid, now)
                            ? -1.0f : reach->WalkToStrikeYd() / config.RunYdPerSec);
                    }
                    who.push_back(member);
                    hands.push_back(std::move(hand));
                }
                std::vector<int> const on = ShareBurners(burners, hands, config);
                for (std::size_t i = 0; i < who.size(); ++i)
                    if (on[i] >= 0)
                        shared[who[i]->Bot] = burning[std::size_t(on[i])]->Guid;
            }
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
            // whose way costs the stack the least area damage goes, one that strikes a kill-first creature only when no other can.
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
                        if (!reach || reach->BeyondHealer || dealer->Held || !dealer->Kicks || (strikesSummoner(*dealer) && !BotCasterEscort::LeavesSummoner(dealer->Ranged, reach->WalkToKickYd())) || taken.count(dealer->Bot) || Refused(lane, dealer->Bot, caster->Guid, now))
                            continue;
                        Order const* const open = lane.OpenOrderOf(dealer->Bot);
                        int const tier = open && open->Target == caster->Guid && open->Pick.Role == TargetRole::Escort ? 0 : !shared.count(dealer->Bot) ? 1 : 2;
                        // A creature that weakens or burns the party keeps those sent to it.
                        if (auto const share = shared.find(dealer->Bot); share != shared.end())
                            if (Enemy const* const struck = party.FindEnemy(share->second); struck && (Weakens(*struck) || Burns(*struck)))
                                continue;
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
                    shared.erase(best->Bot);
                    give(*best, *caster, TargetRole::Escort, uint8(round + 1), 0, 0.0f);
                    ++escorting;
                }
            // A rooted dealer beside a prison breaks it, its own among them.
            auto const breaksPrison = [&](Dealer const& dealer)
            {
                return dealer.Rooted && std::any_of(party.Enemies.begin(), party.Enemies.end(), [&](Enemy const& enemy)
                {
                    Reach const* const reach = enemy.Prison && enemy.Health ? ReachOf(dealer, enemy.Guid) : nullptr;
                    return reach && reach->FromSpot && !Refused(lane, dealer.Bot, enemy.Guid, now);
                });
            };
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
                    if (dealer->Ranged || !dealer->Kicks || strikesSummoner(*dealer) || taken.count(dealer->Bot) || shared.count(dealer->Bot) || breaksPrison(*dealer) || Refused(lane, dealer->Bot, caster->Guid, now)
                        || (!caster->Handler.IsEmpty() && dealer->Bot != caster->Handler))
                        continue;
                    Reach const* const reach = ReachOf(*dealer, caster->Guid);
                    if (!reach || reach->BeyondHealer)
                        continue;
                    Order const* const open = lane.OpenOrderOf(dealer->Bot);
                    int const tier = open && open->Target == caster->Guid && open->Pick.Role == TargetRole::Guard ? 0 : 1;
                    if (!best || tier < bestTier || (tier == bestTier && (reach->DistanceYd < bestYd
                        || (reach->DistanceYd == bestYd && dealer->Bot < best->Bot))))
                    {
                        best = dealer;
                        bestTier = tier;
                        bestYd = reach->DistanceYd;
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
                float const seconds = std::max(add->EtaSec - config.ReactionSec, config.MinSec);
                float const need = float(add->Health) / seconds * config.Margin;
                // Candidates: the dealers on it now, then ranged that reach it from their spot (nearest first), then the
                // nearest others.
                struct Candidate { Dealer const* D; int Tier; float Yd; };
                std::vector<Candidate> candidates;
                for (Dealer const* dealer : free)
                {
                    if (taken.count(dealer->Bot) || Refused(lane, dealer->Bot, add->Guid, now))
                        continue;
                    Reach const* const reach = ReachOf(*dealer, add->Guid);
                    if (!reach)
                        continue;
                    Order const* const open = lane.OpenOrderOf(dealer->Bot);
                    int const tier = open && open->Target == add->Guid && open->Pick.Role == TargetRole::Add ? 0
                        : dealer->Ranged && reach->FromSpot ? 1 : 2;
                    candidates.push_back({ dealer, tier, reach->DistanceYd });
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
                    sum += rateOf(*candidate.D);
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
                    if (!taken.count(dealer->Bot) && (!meleeFocus || meleeStays(*dealer)))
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
            // The enemy a member takes: the focus when it reaches it; on trash the first creature by rank it reaches, or before a
            // creature whose casts take no health from the party the first one away from the stack that is worth its walk.
            std::vector<Enemy const*> ranked;
            std::vector<Enemy const*> const carried = CarriedOf(party);
            float freeRate = 0.0f;
            if (party.Trash)
            {
                for (Enemy const& enemy : party.Enemies)
                    if (enemy.Kind == UnitKind::Priority && !enemy.NoDamage && enemy.Health)
                        ranked.push_back(&enemy);
                std::sort(ranked.begin(), ranked.end(), [](Enemy const* a, Enemy const* b)
                {
                    return a->Rank != b->Rank ? a->Rank < b->Rank : a->SpawnOrder < b->SpawnOrder;
                });
                for (Dealer const* dealer : free)
                    if (!taken.count(dealer->Bot))
                        freeRate += rateOf(*dealer);
            }
            // The dealers other than \a self on \a enemy: those this plan sends and those that hold an open order on it.
            auto const strikersOf = [&](ObjectGuid enemy, ObjectGuid self)
            {
                std::set<ObjectGuid> on;
                for (Order const& order : plan)
                    if (order.Target == enemy && order.Bot != self && order.Pick.Role == TargetRole::Focus)
                        on.insert(order.Bot);
                for (Dealer const* other : free)
                    if (Order const* const open = lane.OpenOrderOf(other->Bot); open && open->Target == enemy && other->Bot != self
                        && open->Pick.Role == TargetRole::Focus && open->Party == party.Guid)
                        on.insert(other->Bot);
                return uint32(on.size());
            };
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
                auto const share = shared.find(dealer.Bot);
                // A rooted dealer breaks a prison it reaches, by rank (the tank's first), before one it cannot walk to. Those left to the area
                // damage come after every other enemy it reaches.
                auto const prisonBeside = [&](bool left) -> Enemy const*
                {
                    for (Enemy const* enemy : ranked)
                        if (Reach const* const reach = enemy->Prison && left == (enemy->DueSec > 0.0f) ? ReachOf(dealer, enemy->Guid) : nullptr;
                            reach && reach->FromSpot && !Refused(lane, dealer.Bot, enemy->Guid, now))
                            return enemy;
                    return nullptr;
                };
                if (dealer.Rooted)
                    if (Enemy const* const beside = prisonBeside(false))
                        return beside;
                Enemy const* first = nullptr;
                for (Enemy const* enemy : ranked)
                    // One that burns the party has the dealers `ShareBurners` sent.
                    if (share != shared.end() ? enemy->Guid == share->second
                        : enemy->DueSec <= 0.0f && (dealer.Role != MemberRole::Dealer || !Burns(*enemy)) && open(*enemy))
                    {
                        first = enemy;
                        break;
                    }
                // Its own strike order comes before the stand's priority enemy, not before a kill-first creature.
                if (share == shared.end() && !dealer.Strikes.IsEmpty() && (!first || first->Guid == party.Priority || first->Rank >= STRIKE_ORDER_RANK))
                    if (Enemy const* const own = party.FindEnemy(dealer.Strikes); own && own->Health && !own->NoDamage && open(*own))
                        first = own;
                if (!first && dealer.Rooted)
                    first = prisonBeside(true);
                if (!first || share != shared.end() || first->Away || first->CastLossPct > 0.0f)
                    return first;
                float const focusRate = freeRate * std::min(config.FocusEnemies / float(std::max(party.Fighting, 1u)), 1.0f);
                float beforeSec = 0.0f;     // until the creatures of the stack ranked before it are dead
                for (Enemy const* enemy : ranked)
                {
                    float const killSec = focusRate > 0.0f ? float(enemy->Health) / focusRate : 0.0f;
                    if (!enemy->Away)
                    {
                        if (enemy->DueSec <= 0.0f)
                            beforeSec += killSec;
                        continue;
                    }
                    if (!open(*enemy) || enemy->DueSec > 0.0f || enemy->CastLossPct <= 0.0f || killSec <= 0.0f || meleeKept(dealer, *enemy))
                        continue;
                    // A dealer sent to it stays on it.
                    if (Order const* const held = lane.OpenOrderOf(dealer.Bot); held && held->Target == enemy->Guid && held->Party == party.Guid)
                        return enemy;
                    float const waitSec = enemy->StackArrivalSec >= 0.0f ? std::min(beforeSec, enemy->StackArrivalSec) : beforeSec;
                    float const walkSec = ReachOf(dealer, enemy->Guid)->WalkToStrikeYd() / config.RunYdPerSec;
                    if (walkSec > config.FarWalkSec && strikersOf(enemy->Guid, dealer.Bot) >= config.FarStrikers)
                        continue;
                    if (WorthWalk(*enemy, walkSec, killSec, waitSec, enemy->StackArrivalSec,
                            party.Fighting, 1.0f, party.Burst, config))
                        return enemy;
                }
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
                    if (!own || own->Kind != UnitKind::Priority || (!member->Tanking.IsEmpty() && member->Tanking != own->Guid && !shared.count(member->Bot)))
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
