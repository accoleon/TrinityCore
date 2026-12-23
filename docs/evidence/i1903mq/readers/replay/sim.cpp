#include "BotOrderBoard.h"
#include "BotPriorityEnemy.h"
#include "BotTargetPlanner.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <cstdio>
static int TurnsN=0;
namespace
{
    using namespace BotTargetPlan;

    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    ObjectGuid const Raid = Guid(900);
    ObjectGuid const Nekzali = Guid(500);
    ObjectGuid const Echo1 = Guid(601);
    ObjectGuid const Echo2 = Guid(602);
    ObjectGuid const Amani1 = Guid(701);
    ObjectGuid const Amani2 = Guid(702);
    constexpr uint32 Now = 100000;

    struct Fixture
    {
        BotOrder::Board Orders;
        State LaneState;
        Lane TheLane{ Orders, LaneState };
        Config Cfg = []
        {
            Config config;
            config.ReactionSec = 3.0f;
            config.Margin = 1.3f;
            return config;
        }();

        std::vector<Order> PlanAndCommit(Snapshot const& snapshot)
        {
            TheLane.Sweep(snapshot, Cfg);
            std::vector<Order> plan = Plan(snapshot, TheLane, Cfg);
            TheLane.Commit(snapshot, plan, Cfg);
            return plan;
        }

        Order const* OpenOf(ObjectGuid bot) const { return TheLane.OpenOrderOf(bot); }
    };

    Enemy MakeEnemy(ObjectGuid guid, uint32 entry, UnitKind kind, int32 rank, uint64 health, bool noDamage = false, float eta = 0.0f)
    {
        Enemy enemy;
        enemy.Guid = guid;
        enemy.Entry = entry;
        enemy.Name = "unit";
        enemy.Kind = kind;
        enemy.Rank = rank;
        enemy.SpawnOrder = guid.GetCounter();
        enemy.Health = health;
        enemy.MaxHealth = health;
        enemy.NoDamage = noDamage;
        enemy.EtaSec = eta;
        return enemy;
    }

    Dealer MakeDealer(uint64 low, bool ranged, float rate, std::vector<ObjectGuid> const& reach, float yd = 20.0f)
    {
        Dealer dealer;
        dealer.Bot = Guid(low);
        dealer.Name = "dealer" + std::to_string(low);
        dealer.Ranged = ranged;
        dealer.RatePerSec = rate;
        for (ObjectGuid const& enemy : reach)
            dealer.Reaches.push_back({ enemy, yd + float(low) * 0.1f, true });
        return dealer;
    }

    Snapshot Fight(std::vector<Enemy> enemies, std::vector<Dealer> dealers, uint32 now = Now)
    {
        Snapshot snapshot;
        snapshot.NowMs = now;
        Party party;
        party.Guid = Raid;
        party.Encounter = 3470;
        party.Enemies = std::move(enemies);
        party.Dealers = std::move(dealers);
        snapshot.Parties.push_back(std::move(party));
        return snapshot;
    }

    std::size_t CountOn(std::vector<Order> const& plan, ObjectGuid target, BotOrder::TargetRole role)
    {
        std::size_t n = 0;
        for (Order const& order : plan)
            if (order.Target == target && order.Pick.Role == role)
                ++n;
        return n;
    }
}

namespace { ObjectGuid const PackSpirit = Guid(802); }
namespace
{
    ObjectGuid const StackEffigy = Guid(803);
    ObjectGuid const Tender1 = Guid(821);
    ObjectGuid const Tender2 = Guid(822);
    ObjectGuid const Tender3 = Guid(823);

    // A stand of sixteen: the Spirit of Hunger is the priority enemy, a Starvation Effigy beside it, three melee dealers of 1.1M a second.
    Snapshot Stand(uint64 effigyHealth, float areaPerSec, float secondCastSec, uint32 tenders = 0, uint32 now = Now)
    {
        Enemy effigy = MakeEnemy(StackEffigy, 1, UnitKind::Priority, 0, effigyHealth);
        effigy.CastLossPct = 15.0f;
        effigy.CastPeriodSec = 6.0f;
        effigy.NextCastSec = secondCastSec - 6.0f;
        effigy.CastMaxStacks = 4;
        effigy.SecondCastSec = secondCastSec;
        effigy.AreaPerSec = areaPerSec;
        std::vector<Enemy> enemies = { effigy, MakeEnemy(PackSpirit, 2, UnitKind::Priority, 5, 40000000) };
        std::vector<ObjectGuid> const casters = { Tender1, Tender2, Tender3 };
        for (uint32 i = 0; i < tenders; ++i)
            enemies.push_back(MakeEnemy(casters[i], 3, UnitKind::Guard, 0, 20000000));
        std::vector<Dealer> dealers;
        for (uint64 i = 1; i <= 3; ++i)
        {
            Dealer dealer = MakeDealer(i, false, 900000.0f + 100000.0f * float(i), { StackEffigy, PackSpirit });
            dealer.Kicks = true;
            for (uint32 t = 0; t < tenders; ++t)
                dealer.Reaches.push_back({ casters[t], 14.0f, false });
            dealers.push_back(dealer);
        }
        Snapshot snapshot = Fight(enemies, dealers, now);
        snapshot.Parties[0].Encounter = 0;
        snapshot.Parties[0].Trash = true;
        snapshot.Parties[0].HasPriority = true;
        snapshot.Parties[0].Fighting = 16;
        return snapshot;
    }
}


int main(){
    struct Result { double Life; double DealerSec; };
    auto const run = [](double areaPerSec, double stackPerSec, double areaLater = -1.0, double fallsAtSec = 0.0)
    {
        double const rate[3] = { 857000.0, 1428000.0, 1287000.0 }, moves[3] = { 99000.0, 40000.0, 107000.0 };
        Fixture f; TurnsN=0; ObjectGuid lastT[3];
        double health = 3530000.0, dealerSec = 0.0;
        double since[3] = { -1.0, -1.0, -1.0 };
        for (uint32 ms = 0; ms < 40000; ms += 500)
        {
            double const t = ms / 1000.0;
            uint32 const now = Now + ms;
            Watched const watched = f.TheLane.Watch(StackEffigy, uint64(health), now);
            float next = t < 2.0 ? 7.0f : float(8.1 - t);
            while (next <= 0.0f)
                next += 6.1f;
            Snapshot stand = Stand(uint64(health), float(stackPerSec), next + (t < 8.1 ? 6.1f : 0.0f), 0, now);
            stand.Parties[0].Summoner = true;
            Enemy& effigy = stand.Parties[0].Enemies[0];
            effigy.CastPeriodSec = 6.1f;
            effigy.WatchedSec = float(watched.AtMs - watched.SinceMs) / 1000.0f;
            if (watched.AtMs != watched.SinceMs)
                effigy.OwnPerSec = watched.LossPerSec;
            for (std::size_t i = 0; i < 3; ++i)
                stand.Parties[0].Dealers[i].RatePerSec = float(rate[i]);
            stand.Parties[0].Dealers[1].FocusEnemies = BotPriorityEnemy::FocusEnemies(103);
            stand.Parties[0].Dealers[2].TurnsLast = BotPriorityEnemy::TurnsLast(71);
            std::vector<Order> const plan = f.PlanAndCommit(stand);
            double loss = t < 1.5 ? 0.0 : t >= fallsAtSec && areaLater >= 0.0 ? areaLater : areaPerSec;
            for (std::size_t i = 0; i < 3; ++i)
            {
                Order const* const open = f.OpenOf(stand.Parties[0].Dealers[i].Bot);
                if (open && open->State == BotOrder::OrderState::Issued)
                    f.TheLane.Ack(open->Id, Reason::None, now);
                bool const on = open && open->Target == StackEffigy; if (open && !lastT[i].IsEmpty() && lastT[i] != open->Target) ++TurnsN; if (open) lastT[i] = open->Target;
                since[i] = !on ? -1.0 : since[i] < 0.0 ? t : since[i];
                dealerSec += on ? 0.5 : 0.0;
                if (on && t - since[i] >= 1.0)
                    f.TheLane.ReportDamage(open->Id, open->Pick.Damage + uint64(moves[i] * 0.5), now);
                loss += on && t - since[i] >= 1.0 ? moves[i] : 0.0;
            }
            health -= loss * 0.5;
            if (health <= 0.0)
                return Result{ t + 0.5, dealerSec };
        }
        return Result{ 40.0, dealerSec };
    };

    double p[][4]={{270e3,280e3,-1,0},{200e3,200e3,-1,0},{400e3,400e3,-1,0},{150e3,280e3,-1,0},{100e3,100e3,-1,0},{260e3,260e3,100e3,5},{300e3,300e3,100e3,6},{340e3,340e3,100e3,6}};
    for(auto&x:p){ Result r=run(x[0],x[1],x[2],x[3]); std::printf("area %3.0fk stack %3.0fk later %4.0fk: life %4.1f s, dealers %4.1f s, turns %d\n",x[0]/1e3,x[1]/1e3,x[2]/1e3,r.Life,r.DealerSec,TurnsN);}
    double life=0,ds=0;int n=0,late=0,tu=0; for(double a=60e3;a<=420e3;a+=20e3)for(double k=0.6;k<=1.61;k+=.2){Result r=run(a,a*k);life+=r.Life;ds+=r.DealerSec;tu+=TurnsN;late+=r.Life>14.2;++n;}
    std::printf("%d lives over area 60-420k: mean life %.1f s, dealers %.1f s, turns %.1f, second cast finished %d\n",n,life/n,ds/n,double(tu)/n,late);
}