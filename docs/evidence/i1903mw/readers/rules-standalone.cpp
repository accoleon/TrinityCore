#include <cassert>
#include <cmath>
#include <cstdio>
#include "GuardianStatRules.h"
#include "BloodDeathKnightRules.h"
int main(){ using namespace GuardianStatRules; auto eq=[](double a,double b,double e=1e-3){ if(std::abs(a-b)>e*std::max(1.0,std::abs(b))){printf("FAIL %f %f\n",a,b);return 1;}return 0;};
int f=0; f+=eq(HastePct(1),0)+eq(HastePct(.8f),25)+eq(HastePct(1.2f),0); float g=SwingDamage(6000*.474f,2000); f+=eq(g,948)+eq(SwingDamage(18000,BLOOD_BEAST_SWING)/g,3.16,.01)+eq(SwingDamage(6000*RUNE_WEAPON_ATTACK_POWER,RUNE_WEAPON_SWING)/g,1.23,.01);
f+=eq(EarthElementalAttackPower(4000,0),1000)+eq(EarthElementalAttackPower(4000,80),1800)+eq(BloodDeathKnightRules::WithoutCrit(21000,2.1),10000)+eq(BloodDeathKnightRules::WithoutCrit(10000,1),10000); printf("failures %d of 10\n",f); return f;}
