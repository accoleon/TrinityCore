// Stdin line protocol around BotLustSchedule. One request per line:
//  ready d1 exp taken freeIn | now: boss forced named h,h,.. | pulls: number:gather:walk:boss:forced:named:h,h,..;...
#include "BotLustSchedule.h"
#include <cstdio>
#include <iostream>
#include <sstream>
using namespace BotLustSchedule;
static std::vector<double> H(std::string const& s){std::vector<double> v;std::stringstream ss(s);std::string x;while(std::getline(ss,x,','))if(!x.empty())v.push_back(std::stod(x));return v;}
int main(){std::string line;Config c;while(std::getline(std::cin,line)){std::stringstream ss(line);std::string a,b,d;std::getline(ss,a,'|');std::getline(ss,b,'|');std::getline(ss,d,'|');
 std::stringstream sa(a);double ready,freeIn;Party p;double elapsed,start;sa>>ready>>p.Damage>>p.AoeExp>>p.Taken>>freeIn>>elapsed>>start;std::stringstream sb(b);int boss,forced,named;std::string h;sb>>boss>>forced>>named>>h;auto hv=H(h);
 Fight now;now.Boss=boss;now.Creatures=hv.size();now.Sec=KillSec(hv,p,c);now.Worth=Worth(hv,p,boss,forced,named,c);
 std::vector<Pull> pulls;std::stringstream sd(d);std::string one;while(std::getline(sd,one,';')){std::stringstream so(one);std::string f[7];for(auto&x:f)std::getline(so,x,':');Pull q;q.Number=std::stoul(f[0]);q.Gather=std::stoul(f[1]);q.WalkYd=std::stod(f[2]);q.Boss=f[3]=="1";q.Forced=f[4]=="1";q.Named=f[5]=="1";q.Health=H(f[6]);pulls.push_back(q);}
 double left=RouteSec(pulls,p,c);if(start>=0)p.Pace=PaceOf(elapsed,start,left,c);
 auto later=Fights(pulls,p,freeIn<0?now.Sec:freeIn,c);Decision r=Decide(now,later,ready,c);
 printf("%d %.2f %.2f %.2f %u %.0f %.2f %d %.0f %.0f %.2f",int(r.Cast),now.Worth,r.CastWorth,r.HoldWorth,r.NextPull,r.NextInSec,r.NextWorth,int(PotionWaits(now.Worth,r.NextInSec,r.NextWorth,c)),now.Sec,left,p.Pace);
 for(auto&f:later)printf(" %u@%.0f/%.0fs/n%u/%.1f",f.Pull,f.InSec,f.Sec,f.Creatures,f.Worth);printf("\n");fflush(stdout);}}
