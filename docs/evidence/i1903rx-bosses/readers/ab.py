"""per boss ability: log vs ours, casts/min, hits per cast, targets struck, unmitigated and after-mitigation % maxhp"""
import sys,sqlite3,collections as C,statistics as S
from lg import load,RUNS
def q(v,f='%.0f'):
    v=sorted(v); n=len(v)
    return '-' if not v else f%v[n//2]+'('+f%v[n//10]+'..'+f%v[min(n-1,n*9//10)]+')'
BOSS={'H':('The Hoardmonger',3207),'S':('Sentinel of Winter',3208)}
def rows_log(run,b):
    o=load(run); ref=None
    p=next((p for p in o['rec']['pulls'] if p.get('boss')==BOSS[b][0]),None)
    if not p: return None
    a,e=p['fight_start_s'],p['fight_end_s']
    ev0=o['ev']['CastsFriendlies']; 
    H=[]
    R=o.setdefault('t0',None)
    return o,a,e
if __name__=='__main__':
    b=sys.argv[1]
    for run in RUNS:
        x=rows_log(run,b)
        if not x: continue
        o,a,e=x
        D=[h for h in o['ev']['DamageTakenFriendlies'] if h['type']=='damage' and a-1<=h['s']<=e+1 and h['targetID'] in o['pl']]
        by=C.defaultdict(list)
        for h in D: by[h['abilityGameID']].append(h)
        mins=(e-a)/60
        print('##',run,RUNS[run],'%.0f s'%(e-a))
        for sp,hs in sorted(by.items(),key=lambda k:-sum(h['amount']+h.get('absorbed',0) for h in k[1])):
            waves=[]
            for h in sorted(hs,key=lambda h:h['s']):
                if not waves or h['s']-waves[-1][0]>1.0: waves.append((h['s'],set()))
                waves[-1][1].add(h['targetID'])
            print('  %-22s %8d hits/min %5.1f waves/min %5.2f struck %.1f raw k %s taken%%max %s absorbed%% %s'%(o['ab'].get(sp,sp) if not isinstance(o['ab'].get(sp),dict) else o['ab'][sp].get('name'),sp,len(hs)/mins,len(waves)/mins,sum(len(w[1]) for w in waves)/len(waves),q([h.get('unmitigatedAmount',0)/1000 for h in hs]),q([100*(h['amount']+h.get('absorbed',0))/(h.get('maxHitPoints') or 1e9) for h in hs]),q([100*h.get('absorbed',0)/max(1,h['amount']+h.get('absorbed',0)) for h in hs])))
