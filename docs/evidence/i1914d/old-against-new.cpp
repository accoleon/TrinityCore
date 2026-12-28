// The planner functions before (oldwalk.h, oldface.h, oldcurve.h: the headers at 47846853a33 in namespaces of their own; soak.h: both circle searches) against the changed ones.
#include "BotGroundWalk.h"
#include "oldwalk.h"
#include "BotTankFacing.h"
#include "oldface.h"
#include "BotTakenCurve.h"
#include "oldcurve.h"
#include "BotHypot.h"
#include <array>
#include <random>
#include <cstdio>
#include <cstring>
using BotGroundWalk::Disk;
#include "soak.h"
std::mt19937 g(7);
float U(float a,float b){return std::uniform_real_distribution<float>(a,b)(g);}
int N(int a,int b){return std::uniform_int_distribution<int>(a,b)(g);}
int main(){
 long bad=0,n=0,around=0;
 for(int k=0;k<4000;k++){ std::vector<Disk> d; for(int i=N(0,8);i--;){Disk x{};x.X=U(-15,15);x.Y=U(-15,15);x.Radius=U(1,7);d.push_back(x);}
  BotGroundWalk::Config c;OldWalk::Config o; if(N(0,1)){c.Bound.X=o.Bound.X=U(-3,3);c.Bound.Radius=o.Bound.Radius=U(8,25);}
  float a=U(-15,15),b=U(-15,15),e=U(-15,15),f=U(-15,15);
  auto p=BotGroundWalk::NextStep(a,b,e,f,d,c);auto q=OldWalk::NextStep(a,b,e,f,d,o);n++;around+=p.Around;
  static_assert(sizeof p==sizeof q);
  if(p.X!=q.X||p.Y!=q.Y||p.Around!=q.Around||p.InsideYd!=q.InsideYd||p.WayYd!=q.WayYd||p.StraightInsideYd!=q.StraightInsideYd)bad++;}
 printf("walk %ld around %ld differ %ld\n",n,around,bad);
 bad=n=0; for(int k=0;k<60000;k++){ std::vector<BotPackFacing::Enemy> e;std::vector<OldPackFacing::Enemy> o;std::vector<BotPackFacing::Shape> s;
  for(int i=N(0,12);i--;){float b=U(0,6.2832f),d=U(0,40),r=U(0,3);bool m=N(0,1);e.push_back({b,d,r,m});o.push_back({b,d,r,m});}
  for(int i=N(0,4);i--;)s.push_back({N(0,1)?U(0,1.6f):0.f,N(0,1)?U(1,5):0.f,U(5,40),U(0,1)});
  float c=U(0,6.2832f),w=U(0,3.14f),cur=U(0,6.2832f),fw=N(0,1)?0.5f:0,b1,b2; n++;
  if(BotPackFacing::Best(c,w,cur,e,s,fw,b1)!=OldPackFacing::Best(c,w,cur,o,s,fw,b2)||b1!=b2||BotPackFacing::Score(cur,e,s,fw)!=OldPackFacing::Score(cur,o,s,fw))bad++;}
 printf("facing %ld differ %ld\n",n,bad);
 bad=n=0; for(int k=0;k<400000;k++){ std::vector<BotTakenRule::Timing> a;std::vector<double> m; for(int i=N(0,6);i--;){a.push_back({N(0,3)==0,N(0,4)==0?-1:N(0,12)*500});m.push_back(U(0.3f,1.2f));}
  auto tot=[&](auto const& st){double t=1;for(size_t i=0;i<a.size();i++)if(st(a[i]))t*=m[i];return t;};
  uint32 f=N(0,14)*500+N(-1,1)*(N(0,1));if(int32(f)<0)f=0;uint32 to=N(0,1)?f:f+N(0,5000);
  auto c=BotTakenCurve::Build(a,tot,f,to);auto o=OldCurve::Build(a,tot);n++;
  if(c.At(f)!=o.At(f)||c.MeanOver(f,to)!=o.MeanOver(f,to))bad++;}
 printf("curve %ld differ %ld\n",n,bad);
 bad=n=0;long none=0; for(int k=0;k<30000;k++){ std::vector<GroundArea> gr,h; for(int i=N(0,5);i--;)gr.push_back({U(-12,12),U(-12,12),U(1,6)}); for(int i=N(0,2);i--;)h.push_back({U(-9,9),U(-9,9),U(2,10)});
  std::optional<GroundArea> fl; if(N(0,1))fl=GroundArea{U(-5,5),U(-5,5),U(5,30)}; std::optional<std::pair<float,float>> held; if(N(0,1))held={U(-6,6),U(-6,6)};
  float r=U(0.3f,9);std::pair<float,float> me{U(-15,15),U(-15,15)};auto p=NewS::SearchCircleStand(0.3f,-0.7f,r,gr,h,me,held,fl);auto q=OldS::SearchCircleStand(0.3f,-0.7f,r,gr,h,me,held,fl);n++;none+=!p;if(p!=q)bad++;}
 printf("circle %ld none %ld differ %ld\n",n,none,bad);
 bad=0;for(int k=0;k<20000000;k++){float s=std::ldexp(1.f,N(-20,16));float x=U(-1,1)*s,y=U(-1,1)*s;if(BotHypot(x,y)!=std::hypot(x,y))bad++;} printf("hypot 20000000 differ %ld\n",bad);
}
