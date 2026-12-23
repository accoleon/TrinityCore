#include "nav.h"
#include "BotGroundWalk.h"
#include "BotPullChainRules.h"
#include <cmath>
#include <map>
#include <fstream>
#include <random>
#include <algorithm>
using namespace std; namespace R=BotPullChainRules; namespace G=BotGroundWalk; struct P{double t;float x,y;};
Nav N; typedef vector<pair<float,float>> W;
W pth(float x,float y,float X,float Y){ W o; for(auto&q:N.path(x,y,101,X,Y,101))o.push_back({q.x,q.y}); return o; }
float len(W const&w){float l=0;for(size_t i=1;i<w.size();i++)l+=hypot(w[i].first-w[i-1].first,w[i].second-w[i-1].second);return l;}
// old: the leg by geometry only
void legOld(float x,float y,float&X,float&Y,vector<G::Disk>const&g){ auto l=G::WalkRound(x,y,X,Y,g,{1.25f}); if(l.Around&&l.InsideYd<l.StraightInsideYd&&hypot(l.X-x,l.Y-y)>=0.5f){X=l.X;Y=l.Y;} }
struct Leg{double ms=-1,hold=-1,cross=-9;float tx,ty,x,y;};
bool legNew(Leg&L,double t,float mx,float my,float&X,float&Y,vector<G::Disk> g,double holdMax){ // WalkPastGround
 erase_if(g,[&](auto&d){return hypot(d.X-mx,d.Y-my)>d.Radius+20;}); if(g.empty())return true; auto rim=g; for(auto&d:rim)d.Radius+=1; float tx=X,ty=Y;
 if(L.ms>=0&&t-L.ms<3&&hypot(L.tx-tx,L.ty-ty)<=1&&hypot(L.x-mx,L.y-my)>1&&G::InsideYards(mx,my,L.x,L.y,rim)<=0){X=L.x;Y=L.y;return true;} L.ms=-1;
 W p{{mx,my}}; for(auto&q:pth(mx,my,X,Y))p.push_back(q); auto m=G::FirstGround(p,rim,20,0.25f); if(!m.Meets)return true; bool has=false; G::Step l;
 if(m.HasExit){ l=G::WalkRound(mx,my,m.X,m.Y,g,{1.25f}); float yd=hypot(l.X-mx,l.Y-my); if(yd>=1&&G::InsideYards(mx,my,l.X,l.Y,rim)<=0){ W w=pth(mx,my,l.X,l.Y); has=!w.empty()&&hypot(w.back().first-l.X,w.back().second-l.Y)<1&&len(w)<=yd*1.5f+1; has=has&&G::PathClear(w,rim); } }
 if(has){L.ms=t;L.tx=tx;L.ty=ty;L.x=l.X;L.y=l.Y;L.hold=-1;X=l.X;Y=l.Y;return true;}
 if(L.hold<0)L.hold=t; if(t-L.hold<holdMax||!m.HasExit)return false; L.cross=t; return true; }
int main(){ N.load("/home/accoleon/wowmidnight-runtime/data/mmaps"); ifstream f("trail.txt"); string n; int k; map<string,vector<P>> all; while(f>>n>>k){ vector<P> q(k); for(auto&a:q)f>>a.t>>a.x>>a.y; all[n]=q; }
 for(int mode=0;mode<3;mode++) for(string want:{"qzac","qzaa"}){ mt19937 rg(5); uniform_real_distribution<float> j(-1,1); vector<G::Disk> g0; if(want=="qzac") g0={{4324.0f,-5027.7f,2.5f},{4328.3f,-5018.6f,2.5f}}; else g0={{4323.0f,-5039.3f,2.5f},{4326.9f,-5036.6f,2.5f}};
 int runs=0,stuck=0; vector<double> v; double hit=0; map<pair<int,int>,int> at;
 for(int i=0;i<600;i++){ auto g=g0; for(auto&d:g){d.X+=0.5f*j(rg);d.Y+=0.5f*j(rg);} auto const&tr=all[want]; float x=4330.f+2*j(rg),y=-5015.f+3*j(rg); Leg L; W go; size_t gi=0; bool mv=false; double done=-1,in=0; float const dt=0.1f;
  for(double t=0;t<30;t+=dt){ if(y<-5045){done=t;break;} uint32 cnt=tr.size(); float tx=tr.back().x,ty=tr.back().y; uint32 w=0; for(uint32 q=cnt;q-->0;) if(hypot(tr[q].x-tx,tr[q].y-ty)>=R::TRAIL_BACK_YD){w=q;break;}
   auto yd=[&](uint32 q){return (float)hypot(tr[q].x-x,tr[q].y-y);}; uint32 nx=R::NextTrailPoint(cnt,w,yd(w),0.f,yd); auto wet=[&](P const&a){return any_of(g.begin(),g.end(),[&](auto&d){return hypot(d.X-a.x,d.Y-a.y)<=d.Radius+1.25f;});}; if(mode&&nx<w)nx=R::DryTrailPoint(nx,w,[&](uint32 i){return wet(tr[i]);}); P s=nx<cnt?tr[nx]:tr[w];
   float left=mv?hypot(go.back().first-x,go.back().second-y):0; bool danger=any_of(g.begin(),g.end(),[&](auto&d){return hypot(d.X-x,d.Y-y)<=d.Radius+1;});
   if(any_of(g.begin(),g.end(),[&](auto&d){return hypot(d.X-x,d.Y-y)<=d.Radius;}))in+=dt;
   if(danger&&!(mode&&t-L.cross<3)){ // the escape: straight out
     auto&d=*min_element(g.begin(),g.end(),[&](auto&a,auto&b){return hypot(a.X-x,a.Y-y)<hypot(b.X-x,b.Y-y);}); float h=max<float>(0.1f,hypot(x-d.X,y-d.Y)),r=d.Radius+1.6f; go=pth(x,y,d.X+(x-d.X)/h*r,d.Y+(y-d.Y)/h*r); gi=1; mv=go.size()>1; }
   else if(R::BeginsStep(mv,left,hypot(s.x-x,s.y-y))){ float lx=s.x,ly=s.y; bool walk=true; if(!mode)legOld(x,y,lx,ly,g); else walk=legNew(L,t,x,y,lx,ly,g,mode==1?5:1.5); if(walk){go=pth(x,y,lx,ly);gi=1;mv=go.size()>1;}else mv=false; }
   float st=7*dt; while(mv&&st>0){ float l=hypot(go[gi].first-x,go[gi].second-y); if(l<=st){x=go[gi].first;y=go[gi].second;st-=l; if(++gi>=go.size())mv=false;} else {x+=(go[gi].first-x)/l*st;y+=(go[gi].second-y)/l*st;st=0;} } }
  ++runs; hit+=in; if(done<0){++stuck;at[{(int)round(x),(int)round(y)}]++;} else v.push_back(done); }
 sort(v.begin(),v.end()); printf("%s %s runs %d stuck30s %d median %.1f p90 %.1f in pool %.2f s a run; stuck at",mode==0?"old":mode==1?"new hold5":"new hold1.5",want.c_str(),runs,stuck,v.empty()?-1:v[v.size()/2],v.empty()?-1:v[v.size()*9/10],hit/runs); vector<pair<int,pair<int,int>>> s; for(auto&a:at)s.push_back({a.second,a.first}); sort(s.rbegin(),s.rend()); for(size_t i=0;i<min<size_t>(4,s.size());i++)printf(" (%d %d)x%d",s[i].second.first,s[i].second.second,s[i].first); puts(""); } }
