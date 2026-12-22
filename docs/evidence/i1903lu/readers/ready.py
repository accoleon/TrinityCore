"""ready.py: members that died of the Feast or the bleed: what stood ready, whether the healer lived and whom it cast on, health at the start; members that lived beside"""
import sys,statistics as S; from fd import *
F,Z=1238725,1238439
LONG={1:{118038:107,97462:155},4:{31224:105,5277:105,1966:15,185311:30},7:{108271:75},2:{498:42,642:210,633:420},11:{22812:42,61336:135,22842:36}}
NM={118038:'Die by the Sword',97462:'Rallying Cry',31224:'Cloak',5277:'Evasion',1966:'Feint',185311:'Crimson Vial',108271:'Astral Shift',498:'Divine Protection',642:'Divine Shield',633:'Lay on Hands',22812:'Barkskin',61336:'Survival Instincts',22842:'Frenzied Regeneration'}
POT=300
for a in sys.argv[1:]:
    tag,lvl=a.split(':')
    for spell,name,win in((F,'Feast',5),(Z,'Razor Dive',11)):
        n=0;K=C.Counter();R=C.defaultdict(C.Counter);H0=[];Hs=[];first=C.Counter();casts=[]
        for r,_ in load(tag,int(lvl)):
            heal,cast=r['fr']; Hh=hoard(r); hp=C.defaultdict(list)
            for x in r['T']: hp[x[1]].append((x[0]-.001,x[8]))
            for x in heal: hp[x[2]].append((x[0],x[5]))
            for v in hp.values(): v.sort()
            dd=[d for d in r['D'] if d[2]==spell and d[0]<Hh]
            healer=next(p for p in r['role'] if r['cls'][p]==2 or (r['cls'][p]==7 and tag!='ks'))
            use=r['raw']['use']
            for t,p,s in dd:
                n+=1; tk=[x[0] for x in r['T'] if x[1]==p and x[4]==spell and t-win-1<x[0]<=t+.05]; t0=min(tk)-1
                v=[h for tt,h in hp[p] if tt<=t0]; h0=v[-1] if v else 100; H0.append(h0)
                dead={d[1] for d in r['D'] if t-60<d[0]<t0}; dead-={g for tt,g,w,k in r['raw']['died'] if w=='revived' and tt<t0 and tt>max([d[0] for d in r['D'] if d[1]==g and d[0]<t0] or [0])}
                K['nobody dead before']+=not dead; K['healer dead']+=healer in dead or any(d[1]==healer and d[0]<t for d in r['D'] if d[0]>t0); K['is healer']+=p==healer
                K['healer controlled/other']+=0
                nc=[c for c in r['raw']['cast'] if c[1]==healer and t0<c[0]<=t and c[4].startswith('cast_')]; casts.append(len(nc)); K['healer casts on it']+=sum(r['names'][p]==c[3] for c in nc); K['healer casts']+=len(nc)
                rd=[]
                for sp,cd in LONG.get(r['cls'][p],{}).items():
                    last=max([tt for tt,g,c in cast if g==p and c==sp and tt<=t] or [-999])
                    st='pressed' if last>=t0-3 else 'ready' if t0-last>cd else 'recovering'
                    if spell==Z and sp==5277: continue
                    R[r['cls'][p],NM[sp]][st]+=1; rd.append(st)
                K['a defensive ready, none pressed']+=('ready' in rd and 'pressed' not in rd)
                pu=[u for u in use if u[1]==p and 'potion' in u[2] and 'heal' in u[2]]; K['potion used in it']+=any(t0<=u[0]<=t for u in pu); K['potion ready unused']+=not any(t-300<u[0]<=t for u in pu)
                bleed=any(x[1]==p and x[4]==(Z if spell==F else F) and t0-2<x[0]<=t for x in r['T']); K['other of the two too']+=bleed
                K['reduced max']+=bool([x for x in r['T'] if x[1]==p and t-1<x[0]<=t+.05 and x[9] and x[9]<.93*max(y[9] or 0 for y in r['T'] if y[1]==p)])
        q=lambda v,p:sorted(v)[int(p*(len(v)-1))] if v else 0
        print('==',a,name,'deaths',n,'start health',[round(q(H0,p)) for p in(.25,.5,.75)],dict(K)); print('   ',{f'{c}:{s}':dict(v) for (c,s),v in sorted(R.items())})
