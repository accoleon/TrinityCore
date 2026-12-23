"""replay_jail.py PICKLES LITE HEADERDIR: every recorded refusal `jailer` of a pull beside a fight, asked again each second with `BotPullJail::Decide` compiled from the
slice's header (the recorded prisons and winds as input) until the pull was drawn in the key. Prints when the rule lets the puller go, when it arrives, and when the
key had the pull's first blow. The wind's need: the recorded one to the Winter Squall and on to its shelter (21.5 s), else twice the yards and 2.8 s."""
import sys,json,math,subprocess,pickle,os
sys.path.insert(0,'/tmp/qt/docs/evidence/i1903qf/readers'); import mj
src='''#include "BotPullJail.h"
#include <cstdio>
using namespace BotPullJail;
int main(){ View v; int j,b,u,h,p,close; float yd; while(std::scanf("%d %d %d %d %d %d %d %f",&j,&b,&u,&h,&p,&v.PrisonMs,&close,&yd)==8){ v.JailerFights=j; v.Beside=b; v.UnderWay=u; v.HazardMeets=h; v.Prisoned=p; v.Dealers=3; v.Near=v.Close=close; v.LegYd=yd; std::printf("%s %u\\n",WaitName(Decide(v)),PauseMs(v)); std::fflush(stdout);} }'''
open('/tmp/qt/rj.cpp','w').write(src)
subprocess.check_call(['g++','-std=c++20','-I/tmp/qt/inc','-I'+sys.argv[3],'/tmp/qt/rj.cpp','-o','/tmp/qt/rj'])
pr=subprocess.Popen(['/tmp/qt/rj'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
def ask(*a):
    pr.stdin.write(' '.join(map(str,a))+'\n'); pr.stdin.flush(); w,p=pr.stdout.readline().split(); return w,int(p)
L=pickle.load(open(sys.argv[2],'rb'))
for P in mj.load(sys.argv[1]):
    s=L['qf'+P['s']]; tk=next(g for g in P['mem'] if mj.role(P['mem'][g])=='tank')
    tombs=sorted((a,b) for g,(a,b) in s['life'].items() if s['ent'][g]==246591); sets=[]
    for a,b in tombs:
        if sets and a-sets[-1][0]<6: sets[-1][1]=max(sets[-1][1],b)
        else: sets.append([a,b])
    winds=[e[0] for e in P['ev'] if e[1]==tk and e[2]=='shelter' and e[3]=='hold' and e[4].get('phase')=='wind']
    jail=max((b for g,(a,b) in s['life'].items() if s['ent'][g] in(241869,241876)),default=0)
    for e in P['ev']:
        d=e[4]
        if e[2]=='pull' and e[3]=='leftover' and d.get('why')=='jailer':
            t0=e[0]; yd=d['beside_yd']; one=d['beside']==1
            sq=[a for g,(a,b) in s['life'].items() if s['ent'][g]==250478 and a>t0]
            nxt=min(sq) if one and sq else min((r[0] for r in [(x[0],) for x in P['ev'] if x[2]=='pull' and x[3]=='pull' and x[4].get('result')=='pulling' and x[0]>t0]),default=None)
            t=t0; go=None; log=[]
            while nxt and t<nxt:
                w=min((x for x in winds if x>t),default=t+38); w=min(w,(max((x for x in winds if x<=t),default=w-50)+50))
                seek=w-t<=6 or any(x<=t<x+11.5 for x in winds)
                n=min((a for a,b in sets if a>t),default=None); inn=any(a<=t<b for a,b in sets)
                jd=min((b for g,(a,b) in s['life'].items() if s['ent'][g] in(241869,241876) and a<=t<b),default=None)
                ms=int((n-t)*1000) if n else 19000
                need=21.5 if one else 2*yd/7+2.8
                _,pause=ask(1,1,0,0,int(inn),ms,3,yd)
                hz=int(not seek and need+pause/1000>w-t)
                if not seek:
                    r,_=ask(1,1,0,hz,int(inn),ms,3,yd)
                    log.append(r+('' if not hz else '/wind'))
                    if r=='none': go=t; break
                else: log.append('shelter')
                if jd is None and not any(a<=t<b for g,(a,b) in s['life'].items() if s['ent'][g] in(241869,241876)): log.append('jailer dead'); break
                t+=1
            arr=go+yd/7+pause/1000 if go else None
            print(P['s'],P['lv'],'refused',round(t0,1),f"{d['creatures']}+{d['beside']} at {yd:.0f} yd | go",go and round(go,1),'arrives',arr and round(arr,1),'| key: first blow',nxt and round(nxt,1),'| earlier by',round(nxt-arr,1) if arr else 0,'|',','.join(dict.fromkeys(log)))
