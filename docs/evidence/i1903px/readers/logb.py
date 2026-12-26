from split import *
import collections
from bisect import bisect_right
SP=(1235125,1234734,1234846,1234681)
def series(r,lo,hi):
    hp=collections.defaultdict(list)
    for ty in('DamageTaken','Healing','Casts'):
        for e in r.events(ty,'Friendlies',lo-12,hi,check=False):
            if 'hitPoints' not in e: continue
            a=e.get('sourceID') if e.get('resourceActor')==1 else e.get('targetID')
            hp[a].append((r.fs(e['timestamp']),100*e['hitPoints']/max(1,e['maxHitPoints']),e.get('absorb',0)/max(1,e['maxHitPoints'])*100,e['maxHitPoints']))
    for v in hp.values(): v.sort(key=lambda x:x[0])
    return hp
def at(s,t):
    i=bisect_right(s,t,key=lambda x:x[0])-1
    return s[i] if i>=0 else (0,0,0,1)
if __name__=='__main__':
    want=sys.argv[1]
    for run in sys.argv[2:]:
        lay,r,d,s,L=log(run); lo,hi=s.boss[3207]; P=r.players(); ab=r.master()[1]
        T=[e for e in r.events('DamageTaken','Friendlies',lo,hi,check=False) if e['targetID'] in P]
        C=[e for e in r.events('Casts','Friendlies',lo-12,hi,check=False) if e['type']=='cast' and e['sourceID'] in P and not e.get('fake')]
        hp=series(r,lo,hi)
        waves=[]
        sp=1235125 if want=='bellow' else 1234734
        for e in T:
            if e['abilityGameID']==sp and not e.get('tick'):
                t=r.fs(e['timestamp'])
                if not waves or t-waves[-1]>8: waves.append(t)
        print(f'=== LOG {run} boss {lo:.0f}-{hi:.0f} waves',[round(w,1) for w in waves])
        for w in waves:
            print(f'-- {w:.1f} ({w-lo:.0f} s in)')
            for g,p in sorted(P.items(),key=lambda x:x[1]['role']):
                E=[e for e in T if e['targetID']==g and w-.3<=r.fs(e['timestamp'])<=w+11]
                h=at(hp[g],w-.3); low=min([x[1] for x in hp[g] if w-.2<=x[0]<=w+11]+[h[1]])
                by=collections.Counter()
                for e in E: by[ab.get(e['abilityGameID'],e['abilityGameID'])[:14]]+= (e.get('amount',0)+e.get('absorbed',0))/h[3]*100
                hit=[e for e in E if e['abilityGameID']==sp and not e.get('tick')]
                sh=lambda e:f"{(e.get('amount',0))/h[3]*100:.0f}+{e.get('absorbed',0)/h[3]*100:.0f}a"+('!' if e['hitType']==10 else '')
                print(f"  {p['spec']:20s} hp {h[1]:3.0f} abs {h[2]:3.0f} hits {' '.join(sh(e) for e in hit):16s} low {low:3.0f} end {at(hp[g],w+10)[1]:3.0f} taken",{k:round(v) for k,v in by.most_common(4)})
                c=[(r.fs(e['timestamp'])-w,ab.get(e['abilityGameID'],e['abilityGameID']),P.get(e.get('targetID'),{}).get('spec','')[:9]) for e in C if e['sourceID']==g and w-6<=r.fs(e['timestamp'])<=w+11]
                print('      ',' '.join(f"{a:.1f}:{b}{('>'+x) if x and x!=p['spec'][:9] else ''}" for a,b,x in c))
