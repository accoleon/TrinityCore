// fury_replay CASES : runs BotChargePlan::PlanCharges over the stored Furies (fury_cases.py). Built by fury_replay.sh against a copy of BotChargePlan.{h,cpp}
// and the two stub headers it writes. Members walk to their order at 7 yd/s, an Echo runs at 14 yd/s and stops on the nearest member within 3.5 yd and both reaches.
#include "BotChargePlan.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
using namespace BotChargePlan;
struct Echo { float At, X, Y, HX, HY; int State; };
struct Who { char Role; std::string Spec; float X, Y, H, Loss, Last; int Hits, LogHits; float Out, Walk; bool Has; float SX, SY; bool Waits; };
int main(int argc, char** argv)
{
    std::ifstream in(argv[1]); std::string line; bool verbose = argc > 2; float loss = argc > 3 ? atof(argv[3]) : 0.25f;
    std::vector<Echo> es; std::vector<Who> ms; float zx=0,zy=0,bx=0,by=0; int left=0; std::string head;
    BotHazard::CreatureChargeRow row; row.InterceptRange=3.5f; row.TargetReach=4.0f;
    std::map<char,float> out, walk, secs, hits, logh; int cases=0, through=0, dead=0, two=0;
    // Every case five times, the members' starts moved by up to 1.5 yd (the first time not): the outcome of one start is chance.
    std::vector<Echo> es0; std::vector<Who> ms0; unsigned seed=7; auto rnd=[&]{ seed=seed*1103515245u+12345u; return float((seed>>16)&1023)/341.0f-1.5f; };
    auto one=[&]{
        if (es.empty() || ms.empty()) return; ++cases;
        for (Who& m : ms) logh[m.Role]+=m.LogHits;
        std::map<uint64,uint64> takers; std::map<uint64,bool> ran; float end=es.back().At+4.0f; Plan plan; float nextPlan=0; float lastStart=-1;
        for (float t=1.0f; t<end; t+=0.05f)
        {
            if (t>=nextPlan)
            {
                nextPlan=t+0.25f; std::vector<Runner> rs; std::vector<Member> v; std::vector<BotHazard::EscapeShape> keep; float startsIn=lastStart<0?std::max(es.front().At-t,0.0f):std::max(1.0f-(t-lastStart),0.0f);
                if (lastStart<0) startsIn=0;  // the plan does not know the first start
                for (size_t i=0;i<es.size();++i)
                {
                    Echo& e=es[i]; if (e.State==2) { BotHazard::EscapeShape s; s.X=e.HX; s.Y=e.HY; s.Radius=5; keep.push_back(s); continue; }
                    if (e.State==0||e.State==1) { BotHazard::EscapeShape s; s.X=e.HX; s.Y=e.HY; s.Radius=5; keep.push_back(s); }
                    Runner r; r.Guid=ObjectGuid{100+i}; r.Row=&row; r.X=e.X; r.Y=e.Y; r.TargetX=zx; r.TargetY=zy; r.Speed=14; r.Reach=3.5f; r.Running=e.State==1;
                    if (!r.Running) { r.StartsInSec=startsIn; startsIn+=1.0f; }
                    if (auto k=takers.find(i); k!=takers.end()) r.Taker=ObjectGuid{k->second};
                    rs.push_back(r);
                }
                for (size_t i=0;i<ms.size();++i)
                {
                    Who& m=ms[i]; Member x; x.Guid=ObjectGuid{1+i}; x.X=m.X; x.Y=m.Y; x.Speed=7; x.First=m.Role=='T'; x.Health=m.H; x.HitLoss=m.Loss; x.SinceHitSec=t-m.Last;
                    x.HasSpot=m.Has; x.SpotX=m.SX; x.SpotY=m.SY; x.Waits=m.Waits; x.HasArena=true; x.ArenaX=4992; x.ArenaY=-4850; x.ArenaYd=45;
                    if (m.Role=='M'||m.Role=='R') { x.HasFoe=true; x.FoeX=bx; x.FoeY=by; x.FoeYd=m.Role=='M'?9.9f:40.0f; }
                    if (m.Role=='H') { x.HasAnchor=true; x.AnchorX=zx; x.AnchorY=zy; x.AnchorYd=37; }
                    v.push_back(x);
                }
                plan=PlanCharges(rs,v,keep); takers.clear();
                for (Share const& s : plan.Shares) takers[s.Runner.V-100]=s.Member.V;
                for (Who& m : ms) m.Has=false;
                for (Order const& o : plan.Orders) { Who& m=ms[o.Member.V-1]; m.Has=true; m.SX=o.X; m.SY=o.Y; m.Waits=o.What==Duty::Wait; }
            }
            for (Who& m : ms)
            {
                m.H=std::min(1.0f,m.H+0.05f*0.05f);
                if (m.Has) { float d=std::hypot(m.SX-m.X,m.SY-m.Y); if (d>1.0f) { float s=std::min(d,0.35f); m.X+=(m.SX-m.X)/d*s; m.Y+=(m.SY-m.Y)/d*s; walk[m.Role]+=s; } }
                secs[m.Role]+=0.05f; if ((m.Role=='M'?10.9f:41.0f)<std::hypot(m.X-bx,m.Y-by)) { out[m.Role]+=0.05f; m.Out+=0.05f; }
            }
            for (size_t i=0;i<es.size();++i)
            {
                Echo& e=es[i]; if (e.State==0 && t>=e.At) { e.State=1; lastStart=t; }
                if (e.State!=1) continue;
                float d=std::hypot(zx-e.X,zy-e.Y); float s=std::min(0.7f,d); if (d>0) { e.X+=(zx-e.X)/d*s; e.Y+=(zy-e.Y)/d*s; }
                Who* near=nullptr; float best=7.0f; for (Who& m : ms) if (float y=std::hypot(m.X-e.X,m.Y-e.Y); y<=best) { best=y; near=&m; }
                if (near) { ++near->Hits; near->H-=near->Loss; near->Last=t; hits[near->Role]++; e.State=2; if (near->H<=0) { ++dead; if (verbose) printf("DEAD %s t=%.1f hits %d echo %zu at %.1f\n",near->Spec.c_str(),t,near->Hits,i,e.At); } }
                else if (std::hypot(zx-e.X,zy-e.Y)<=4.0f) { ++through; e.State=2; }
            }
        }
        for (Who& m : ms) if (m.Role!='T' && m.Hits>1) ++two;
        if (verbose) { printf("%s |",head.c_str()); for (Who& m : ms) printf(" %s out %.1f hits %d",m.Spec.c_str(),m.Out,m.Hits); printf("\n"); }
    };
    auto run=[&]{ es0=es; ms0=ms; for (int k=0;k<5;++k) { es=es0; ms=ms0; if (k) for (Who& m : ms) { m.X+=rnd(); m.Y+=rnd(); } one(); } };
    while (std::getline(in,line))
    {
        std::istringstream s(line); std::string k; s>>k;
        if (k=="F") { run(); es.clear(); ms.clear(); head=line; std::string a,b,c; s>>a>>b>>c>>zx>>zy>>bx>>by; }
        else if (k=="E") { Echo e; s>>e.At>>e.X>>e.Y; e.HX=e.X; e.HY=e.Y; e.State=0; es.push_back(e); }
        else { Who m{}; s>>m.Spec>>m.Role>>m.X>>m.Y>>m.LogHits; m.H=1; m.Loss=m.Role=='T'?0.03f:loss; m.Last=-1000; ms.push_back(m); }
    }
    run();
    printf("%d Furies, let through %d, second hits on a member but the tank %d, health at 0 %d\n",cases,through,two,dead);
    for (auto [r,s] : secs) printf("  %c: %.0f s, out of reach %.0f%%, walked %.1f yd/s, hits %.0f (stored %.0f)\n",r,s,100*out[r]/s,walk[r]/s,hits[r],logh[r]);
}
