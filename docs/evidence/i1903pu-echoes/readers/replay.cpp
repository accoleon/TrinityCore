#include "BotDropPlan.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
using namespace BotDropPlan;
struct Maul { int inst, tries, fury; float sec, bx, by, hp; std::vector<Point> bear, mem; std::vector<std::string> br, mr; bool hasNext=false; Point next; };
struct Spot5 { float x,y,to; };
static const Spot5 G[5]={{5006.5f,-4835,78},{4996.5f,-4843,62},{4991.5f,-4849.5f,45},{4985.5f,-4854,25},{4980.5f,-4857,0}};
int main(int argc,char**argv)
{
    float later=atof(argv[2]), laterR=atof(argv[3]), circle=atof(argv[4]); bool verbose=argc>5;
    std::ifstream in(argv[1]); std::string line; Floor floor; std::vector<Maul> M;
    auto pt=[](std::string const&s,std::string*r){float x,y;char ro[32]="";sscanf(s.c_str(),"%f,%f,%31s",&x,&y,ro);if(r)*r=ro;return Point{x,y};};
    while(std::getline(in,line)){ std::istringstream ss(line); std::string w; ss>>w;
        if(w=="FLOOR"){ int n;ss>>n; floor.Side=47;floor.X0=4992-46;floor.Y0=-4850-46;floor.Cells.assign(47*47,0); while(ss>>w){int i,j;sscanf(w.c_str(),"%d,%d",&i,&j); if(std::abs(i)<=23&&std::abs(j)<=23) floor.Cells[(j+23)*47+i+23]=1;} }
        if(w=="MAUL"){ Maul m; ss>>m.inst>>m.sec>>m.tries>>m.fury>>w; if(w=="None"||w=="BEAR") continue; m.bx=atof(w.c_str()); ss>>m.by>>m.hp>>w; int n; ss>>n; std::string r; for(int i=0;i<n;++i){ss>>w;m.bear.push_back(pt(w,&r));m.br.push_back(r);} ss>>w; while(ss>>w&&w!="NEXT"){m.mem.push_back(pt(w,&r));m.mr.push_back(r);} if(ss>>w){m.hasNext=true;m.next=pt(w,nullptr);} M.push_back(m);} }
    std::vector<float> near,walk,centre; int miss=0,through=0,laneless=0; 
    struct Drop{Point at;int cycle;}; std::vector<Drop> drops; int inst=-1,tries=0;
    for(Maul const&m:M){
        if(m.inst!=inst||m.tries!=tries){drops.clear();inst=m.inst;tries=m.tries;}
        std::erase_if(drops,[&](Drop const&d){return m.fury-d.cycle>=2;});
        Need need; need.AreaYd=8+1.5f; need.TouchYd=3;
        for(auto&d:drops) need.Standing.push_back(d.at);
        Point healer{},tank{}; bool hh=false,ht=false;
        for(size_t i=0;i<m.bear.size();++i){ if(m.br[i]=="healer"){healer=m.bear[i];hh=true;} if(m.br[i]=="tank"){tank=m.bear[i];ht=true;} }
        for(size_t i=0;i<m.mem.size();++i){ if(m.mr[i]=="healer"){healer=m.mem[i];hh=true;} if(m.mr[i]=="tank"){tank=m.mem[i];ht=true;} }
        need.Members=m.mem;
        for(size_t i=0;i<m.bear.size();++i){ Bearer b; b.At=m.bear[i]; b.ReachYd=7*3.4f; bool he=m.br[i]=="healer"; if(he?ht:hh){b.HasAnchor=true;b.Anchor=he?tank:healer;b.AnchorYd=37;} need.Bearers.push_back(b);}
        float side=std::atan2(-4857.f+4835.f,4980.5f-5006.5f); int k=0; while(k<4&&m.hp<=G[k].to) ++k;
        Point nextB{G[k].x-std::cos(side)*6,G[k].y-std::sin(side)*6}; Point at{m.bx,m.by};
        need.Keep.push_back({at,10.9f,2}); need.Keep.push_back({nextB,10.9f,2}); need.Lanes.push_back({nextB,side,24,7});
        if(later>0) for(int s=k;s<5;++s) need.Keep.push_back({{G[s].x+std::cos(side)*4,G[s].y+std::sin(side)*4},laterR,later});
        Config cfg; cfg.CircleYd=circle; auto spots=Plan(floor,need,cfg);
        for(size_t b=0;b<spots.size();++b){ if(!spots[b].Found){++miss;continue;} walk.push_back(spots[b].WalkYd); centre.push_back(Yd(spots[b].At,{4992,-4850})); laneless+=InLane(need.Lanes[0],spots[b].At,0);
            for(auto s:need.Standing) if(WalkPassesYd(need.Bearers[b].At,spots[b].At,s)<=3.25f){++through;break;}
            drops.push_back({spots[b].At,m.fury}); }
        if(m.hasNext&&!drops.empty()){ float d=1e9; for(auto&x:drops) d=std::min(d,Yd(x.at,m.next)); near.push_back(d); if(verbose) printf("%d %.0f hp %.0f next %.1f,%.1f near %.1f\n",m.inst,m.sec,m.hp,m.next.X,m.next.Y,d);}
    }
    auto q=[](std::vector<float> v){std::sort(v.begin(),v.end());char b[80];snprintf(b,80,"p10 %.1f med %.1f p90 %.1f",v[v.size()/10],v[v.size()/2],v[v.size()*9/10]);return std::string(b);};
    int close=0; for(float n:near) close+=n<8;
    printf("later %.0f r %.0f circle %.0f | walk %s | centre %s | near %s <8yd %d of %zu | miss %d through %d inlane %d\n",later,laterR,circle,q(walk).c_str(),q(centre).c_str(),q(near).c_str(),close,near.size(),miss,through,laneless);
}
