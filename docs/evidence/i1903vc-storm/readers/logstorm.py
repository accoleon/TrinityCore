"""logstorm.py RUN..: every storm (Harsh Winds 1252825; announced 4 s before it blows, 11.2 s long) a logged party meets between the valley and Sentinel of Winter.
One block per storm: the tank second by second (place, shelter, yards gone), the creatures that fight at the announcement, those met during it, where the creatures stand
from the tank under the wind, blows dealt per second, the longest stretch without one, the storm's damage and what each member casts. Rows go to a pickle for sums.py."""
import sys,os,math,pickle,collections as C
sys.dont_write_bytecode=True
R='/home/accoleon/wowmidnight/';W='/home/accoleon/wowmidnight-runtime/i1903vc-work/'
sys.path[:0]=[os.path.dirname(os.path.abspath(__file__)),R+'tools/lib',R+'tools/mplus-compare']
import importlib.machinery,importlib.util,pathlib
from windlib import PATCH
def MC():
    l=importlib.machinery.SourceFileLoader('mc',R+'tools/mplus-compare/mplus-compare');s=importlib.util.spec_from_loader('mc',l);m=importlib.util.module_from_spec(s);sys.modules['mc']=m;l.exec_module(m);return m
WARN,LAST=4.0,11.2
# The first storm's second and how many follow until Sentinel of Winter's pull, from the seconds of Harsh Winds on the members (tables/grid-logs.txt).
GRID={'22537757':(626.1,6),'22980036':(592.2,4),'23320902':(611.8,6),'23351536':(595.9,6),'24460440':(616.7,6),'24884139':(643.5,6),'26019547':(643.8,6),'26582959':(650.6,5),'27648502':(538.0,5),'27677950':(632.0,6),
 '24953478':(568.9,1),'26976463':(700.1,1),'27177711':(660.8,1),'27217303':(690.7,1),'27263458':(654.7,1),'27596246':(737.0,1)}
def shelter(p,m=1.5):
    for x,y,a,b,o in PATCH:
        if p and ((p[0]-x)/(a+m))**2+((p[1]-y)/(b+m))**2<=1: return o
    return 0
def near(L,t,tol=2.5):
    b=min(L,key=lambda q:abs(q[0]-t),default=None)
    return b[1:3] if b and abs(b[0]-t)<=tol else None
if __name__=='__main__':
    m=MC();cache=m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'));OUT=[]
    for run in sys.argv[1:]:
        try: r=m.resolve_ref(run,cache);A,ab=r.master();pl=r.players();ow=r.owner()
        except Exception as x: print('==',run,'no log',repr(x)[:120]);continue
        name=lambda i:(ab.get(i) or {}).get('name',str(i)) if isinstance(ab.get(i),dict) else str(ab.get(i,i))
        ent=lambda a:A.get(a,{}).get('gameID') or 0
        try: deb=r.events('Debuffs','Friendlies',check=False)
        except Exception as x: print('==',run,'no debuffs',repr(x)[:120]);continue
        # Sheltered comes with a shelter's ground at any time: a storm is known by Harsh Winds on a member, and by the 50 s of the cycle between two of them.
        hw=sorted(r.fs(e['timestamp']) for e in deb if e.get('abilityGameID')==1252825)
        if run not in GRID: print('==',run,'no storm' if not hw else 'storms not placed: Harsh Winds at '+str([round(t) for t in hw]));continue
        a0,n=GRID[run];w0=[a0+50*i for i in range(n)]
        lo,hi=w0[0]-25,w0[-1]+25
        ev=lambda d,h:r.events(d,h,lo,hi,check=False)
        k=lambda e,w:f"{e.get(w+'ID')}.{e.get(w+'Instance',0) or 0}"
        P=C.defaultdict(list)
        for q,v in r.positions().items():
            a=int(q.split('.')[0]);P[a if a in pl else q]=[(x[0],x[2],-x[1]) for x in v if lo<=x[0]<=hi]
        for v in P.values(): v.sort()
        dd=[(r.fs(e['timestamp']),ow.get(e.get('sourceID'),e.get('sourceID')),k(e,'target'),ent(e.get('targetID')),(e.get('amount') or 0)+(e.get('absorbed') or 0)) for e in ev('DamageDone','Friendlies') if e['type']=='damage' and e.get('targetID') not in pl]
        dt=[(r.fs(e['timestamp']),e['targetID'],k(e,'source'),e['abilityGameID'],e.get('amount',0)+(e.get('absorbed') or 0),e.get('hitPoints'),e.get('maxHitPoints')) for e in ev('DamageTaken','Friendlies') if e['type']=='damage' and e.get('targetID') in pl]
        cs=[(r.fs(e['timestamp']),e['sourceID'],e['abilityGameID']) for e in ev('Casts','Friendlies') if e['type']=='cast' and e.get('sourceID') in pl]
        dead=[(r.fs(e['timestamp']),e['targetID']) for e in ev('Deaths','Friendlies') if e['type']=='death' and e.get('targetID') in pl]
        first,last={},{}
        for t,q in sorted([(x[0],x[2]) for x in dd]+[(x[0],x[2]) for x in dt if ent(int(x[2].split('.')[0]) if x[2].split('.')[0].isdigit() else 0)]): first.setdefault(q,t);last[q]=t
        T=next(a for a in pl if pl[a]['role']=='tank');H=next(a for a in pl if pl[a]['role']=='healer')
        role={a:pl[a]['spec'].split('-')[-1] for a in pl}
        print(f'== log {run} tank {role[T]} storms {[round(x) for x in w0]}')
        for i,w in enumerate(w0):
            a=w-WARN;pos={g:{s:near(P[g],w+s) for s in range(-10,16)} for g in pl}
            tk=pos[T];sh=[shelter(tk[s]) if tk[s] else None for s in range(-10,16)]
            fights=[q for q in first if first[q]<a and last[q]>a-0.5]
            met=sorted((round(first[q]-w,1),ent(int(q.split('.')[0]))) for q in first if a<=first[q]<w+LAST)
            after=sorted((round(first[q]-w,1),ent(int(q.split('.')[0]))) for q in first if w+LAST<=first[q]<w+LAST+12)
            hits=sorted(x[0] for x in dd if a<=x[0]<=w+LAST);edge=[a]+hits+[w+LAST]
            gap=max((round(q-p,1),round(p-w,1)) for p,q in zip(edge,edge[1:]))
            dps=sum(x[4] for x in dd if w<=x[0]<=w+LAST)/LAST/1e6;pre=sum(x[4] for x in dd if a-10<=x[0]<a)/10/1e6
            cy=[]
            for q in fights:
                for s in(6,9):
                    c,t=near(P.get(q,[]),w+s,3),tk[s]
                    if c and t: cy.append(math.dist(c,t))
            into=next((s-10 for s in range(26) if sh[s] and s-10>=-10 and all(x in(None,sh[s]) for x in sh[s:min(s+4,26)])),None)
            path=[p for p in tk.values() if p];gone=sum(math.dist(p,q) for p,q in zip(path,path[1:]))
            d=[x for x in dt if x[3]==1252825 and w-1<=x[0]<=w+LAST+2]
            row=dict(run=run,w=w,i=i,fights=len(fights),met=met,after=after,gap=gap,dps=dps,pre=pre,into=into,shelter=next((x for x in sh[10:21] if x),0),at0=tk[-4],at6=tk[6],apart={role[g]:round(math.dist(pos[g][s],tk[s])) for g in pl for s in(6,) if g!=T and pos[g][s] and tk[s]},cy=cy,gone=gone)
            row['out']={role[g]:sum(1 for s in range(12) if pos[g][s] and not shelter(pos[g][s])) for g in pl}
            row['dmg']={role[g]:(round(sum(x[4] for x in d if x[1]==g)/1e6,2),sum(1 for x in d if x[1]==g)) for g in pl if any(x[1]==g for x in d)}
            row['low']={role[g]:min((round(100*x[5]/x[6]) for x in dt if x[1]==g and a<=x[0]<=w+LAST and x[6] and x[5] is not None),default=None) for g in pl}
            row['dead']=[(round(t-w,1),role[g]) for t,g in dead if a<=t<=w+LAST+6]
            OUT.append(row)
            f=lambda p:'-' if not p else f'({p[0]:.0f},{p[1]:.0f})'
            print(f' storm {i+1} at {w:.0f}: at the announcement {len(fights)} creatures fight, tank {f(tk[-4])}; in shelter {row["shelter"]} from {into} s; goes {gone:.0f} yd from -10 to +15 s')
            print('   tank',' '.join(f'{s}:{f(tk[s])}/{shelter(tk[s]) if tk[s] else "?"}' for s in range(-10,16,2)))
            print('   met during it',met,'| met in the 12 s after',after)
            print(f'   dealt {pre:.2f} M/s before, {dps:.2f} under it; longest without a blow {gap[0]} s from {gap[1]}; creatures from the tank under it {[round(x) for x in sorted(cy)]}')
            print('   s outside',row['out'],'| Harsh Winds M, ticks',row['dmg'],'| lowest %',row['low'],'| yd from tank at +6',row['apart'],'| dead',row['dead'])
            for g in pl:
                q=[(round(t-w),name(s)) for t,p,s in cs if p==g and a<=t<=w+LAST and s>1]
                print('    ',role[g],', '.join(f'{t}:{n}' for t,n in q)[:420])
    pickle.dump(OUT,open(W+'logstorm.pkl','wb'))
