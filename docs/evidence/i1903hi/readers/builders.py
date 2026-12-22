"""Which builder 24 logged Ferals (+21/+23, i1903fy's fetch) press at a stand by living creatures, inside and outside Incarnation/Berserk,
and what one press deals (its hits, its bleed until the next Rake on that creature). Read from /tmp/fy/runs-Feral.pkl."""
import sys,collections as C,statistics as st
sys.dont_write_bytecode=True
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903hi/tree/docs/evidence/i1903fy')
import lib
RUNS=lib.ref_runs('Feral')
B=((4,5),(6,7),(8,9),(10,12),(13,17),(18,99))
for lab,ins in (('inside',True),('outside',False)):
    n=C.defaultdict(C.Counter); pl=C.defaultdict(lambda:C.defaultdict(C.Counter)); val=C.defaultdict(list); wh=C.defaultdict(lambda:[0,0])
    for r in RUNS:
        life={}
        for x in r.dmg: a=life.get(x[3]); life[x[3]]=(a[0] if a else x[0],x[0])
        al=lambda t:sum(a<=t<=b for a,b in life.values())
        inc=[];s=None
        for t,ty,a,k in sorted(r.buffs):
            if a in(102543,106951):
                if ty=='applybuff': s=t
                elif ty=='removebuff' and s is not None: inc.append((s,t)); s=None
        up=[]
        for S in lib.stands(r): up.append((S.S,S.S+S.len))
        cs=[c for c in r.casts if c[1] in(1822,106785,5221)]
        ap=r.ap or 4000
        for c in cs:
            t=c[0]
            if not any(a<=t<b for a,b in up): continue
            if any(a<=t<b for a,b in inc)!=ins: continue
            k=al(t); b=next((b for b in B if b[0]<=k<=b[1]),None)
            if not b: continue
            nm={1822:'Rake',106785:'Swipe',5221:'Shred'}[c[1]]; n[b][nm]+=1; pl[b][id(r)][nm]+=1
            if c[1]==106785: val[b,'Swipe'].append(sum(x[2] for x in r.dmg if x[1]==106785 and -.05<=x[0]-t<.4)/ap)
            if c[1]==1822:
                h=[x for x in r.dmg if x[1]==1822 and -.05<=x[0]-t<.3]; v=sum(x[2] for x in h)
                for tg in {x[3] for x in h}:
                    nx=min([x[0] for x in r.dmg if x[1]==1822 and x[3]==tg and x[0]>t+.5] or [1e9])
                    v+=sum(x[2] for x in r.dmg if x[1]==155722 and x[3]==tg and t<x[0]<min(nx,t+16))
                val[b,'Rake'].append(v/ap)
    print(lab)
    for b in B:
        c=n[b]; tot=sum(c.values())
        if tot<20: continue
        sh=[p['Rake']/sum(p.values()) for p in pl[b].values() if sum(p.values())>=5]
        print('  %2d-%2d'%b,'presses',tot,'Rake %.2f Swipe %.2f Shred %.2f'%tuple(c[x]/tot for x in('Rake','Swipe','Shred')),'| players',len(sh),'share of Rake quarter/median/quarter',[round(q,2) for q in st.quantiles(sh,n=4)] if len(sh)>1 else '','| damage a press / attack power: Rake %.0f Swipe %.0f'%tuple(st.mean(val[b,x]) if val[b,x] else 0 for x in('Rake','Swipe')))
