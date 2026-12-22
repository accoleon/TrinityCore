// The spikes a walk to a mushroom meets in the new field, straight and gone round. usage (the server types stubbed in a Define.h): g++ -std=c++23 -O2 -I DIR_WITH_Define.h -I ../../../src/server/game/Bots field.cpp ../../../src/server/game/Bots/BotGroundWalk.cpp -o field
#include "BotGroundWalk.h"
#include <cstdio>
#include <cmath>
#include <random>
using namespace BotGroundWalk;
int main(){ std::mt19937 g(5); std::uniform_real_distribution<float> j(-1.6f,1.6f),b(-.9f,.9f); 
 double st=0,ro=0,len=0,way=0,es=0,er=0,c1=0; for(int f=0;f<400;f++){ std::vector<Disk> d,c; for(int r0=0;r0<6;r0++){ float r=3.5f+5.5f*r0; int n=std::max(1,(int)std::lround(2.0944f*r/5.5f)); for(int i=0;i<n;i++){ float q=r+j(g),a=1.0472f*(2*(i+.5f)/n-1)+j(g)/r; d.push_back({q*std::cos(a),q*std::sin(a),1.6f}); c.push_back({q*std::cos(a),q*std::sin(a),1.0f}); } }
  float a=b(g),X=24*std::cos(a),Y=24*std::sin(a),x=-3,y=0; auto ent=[&](float ax,float ay,float bx,float by){int n=0; for(auto&k:c){ auto in=[&](float px,float py){return std::hypot(px-k.X,py-k.Y)<=1;}; if(!in(ax,ay)&&InsideYards(ax,ay,bx,by,{k})>0)n++;} return n;};
  st+=InsideYards(x,y,X,Y,c); es+=ent(x,y,X,Y); len+=std::hypot(X-x,Y-y);
  for(int i=0;i<200&&std::hypot(X-x,Y-y)>.01;i++){ Step s=NextStep(x,y,X,Y,d); float l=std::hypot(s.X-x,s.Y-y),q=std::min(l,1.5f),nx=x+(s.X-x)/l*q,ny=y+(s.Y-y)/l*q; er+=ent(x,y,nx,ny); ro+=InsideYards(x,y,nx,ny,c); way+=q; x=nx;y=ny; } }
 printf("spikes met a yard of walk: straight %.4f, round %.4f; way/straight %.3f; yards inside %.3f -> %.3f\n",es/len,er/way,way/len,st/len,ro/way); }
