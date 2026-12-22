"""dive.py: Razor Dive before The Hoardmonger: dives a run, ticks a bleed, bleeds at once on a member, lost a tick, healing, Strikers at once, target class, distance and warning"""
import sys,statistics as S; from fd import *
Z=1238439
for a in sys.argv[1:]:
    tag,lvl=a.split(':'); lvl=int(lvl); per=[];tk=[];lost=[];raw=[];red=[];two=[];cls=C.Counter();al=C.Counter();diedin=0;nb=0;H0=[];Hl=[];str_n=[];str_life=[];ends=C.Counter();rows=[];maxbl=C.Counter();secs=0;dfs=C.Counter();warn=[];dives=0;self_=[]
    for r,_ in load(tag,lvl):
        H=hoard(r); heal,cast=r['fr']
        T=[x for x in r['T'] if x[4]==Z and x[0]<H]; run=C.defaultdict(list)
        for x in T: run[x[1],x[3]].append(x)
        B=[]
        for (p,u),v in run.items():
            v.sort(); cur=[v[0]]
            for x in v[1:]:
                if x[0]-cur[-1][0]>1.7: B.append((p,u,cur)); cur=[]
                cur.append(x)
            B.append((p,u,cur))
        dv=[c for c in r['C'] if c[3]==1238440 and c[0]<H]; dives+=len(dv)
        per.append(len(B)); end=min(H,max(x[0] for x in r['T'])); secs+=end
        ST=[(min(x[0] for x in v),r['killed'].get(k)or max(x[0] for x in v)) for k,v in r['don'].items() if k[0] in(241816,245752) and k[1]]
        for p,u,v in B:
            nb+=1; tk.append(len(v)); cls[r['cls'][p]]+=1; lost+=[(x[5]+x[6]) for x in v]; raw+=[x[7] for x in v]
            t0,t1=v[0][0]-1,v[-1][0]; mx=next((x[9] for x in v if x[9]),1e6)
            o=[w for w in B if w[0]==p and w is not None and w[2] is not v and w[2][0][0]<t1 and w[2][-1][0]>t0]; two.append(len(o))
            d=[y for y in r['D'] if y[1]==p and t0<y[0]<=t1+.6]; diedin+=bool(d)
            hl=sum(x[4] for x in heal if x[2]==p and t0<x[0]<=t1); Hl.append(100*hl/mx/max(1,t1-t0)); self_.append(100*sum(x[4] for x in heal if x[2]==p and x[1]==p and t0<x[0]<=t1)/mx/max(1,t1-t0))
            ds={c for tt,g,c in cast if g==p and t0-4<tt<=t1 and c in DEF[r['cls'][p]]}; dfs[(r['cls'][p],bool(ds))]+=1
            str_n.append(sum(1 for s,e in ST if s-1<=t0+1 and e>=t0))
            if tag!='logs' and d: rows.append(f"   {r['name']} {t0:.0f}+{d[0][0]-t0:.1f} c{r['cls'][p]} by {d[0][2]} ticks {len(v)} other bleeds {len(o)} max {mx/1e3:.0f} lost {sum(x[5]+x[6] for x in v)/1e3:.0f} all other {sum(x[5]+x[6] for x in r['T'] if x[1]==p and t0<x[0]<=d[0][0] and x[4]!=Z)/1e3:.0f} healed {hl/1e3:.0f} def {sorted(ds)}")
        for s in range(int(end)):
            for p in r['role']:
                n=sum(1 for w in B if w[0]==p and w[2][0][0]-1<=s<w[2][-1][0])
                if n: maxbl[n]+=1
        str_life+=[e-s for s,e in ST if s<H]
    print('==',a,'bleeds a run',per,'dives cast',dives,'| ticks a bleed',sorted(C.Counter(tk).items()),'mean %.1f'%S.mean(tk),'| lost+abs a tick k %.0f (raw %.0f)'%(S.median(lost)/1e3,S.median(raw)/1e3),'| bleed overlapped by',sorted(C.Counter(two).items()),'| member-seconds with n bleeds',sorted(maxbl.items()),'\n   bleeds an hour %.0f'%(3600*nb/secs),'| died',diedin,'of',nb,'| healed %/s',[round(q(Hl,p),1) for p in(.25,.5,.75)],'self %.1f'%S.mean(self_),'| Strikers fought at the time',sorted(C.Counter(str_n).items()),'life s',[round(q(str_life,p)) for p in(.25,.5,.75)],'| class',dict(cls),'| own defensive in it',{c:'%d/%d'%(dfs[c,True],dfs[c,True]+dfs[c,False]) for c in cls})
    print('\n'.join(rows))
