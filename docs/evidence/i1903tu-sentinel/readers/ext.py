"""ext.py OUT LOG.pkl...: per stored log the Sentinel of Winter fight: places of every member from every event with a place (map yards), casts of 1235623, strikes of 1235641, member casts, deaths."""
import pickle,sys,collections as C
from multiprocessing import Pool
def one(f):
    d=pickle.load(open(f,'rb')); T=d['T']; act=d['act']; pl=d['pl']
    bid=[k for k,v in act.items() if v.get('gameID')==244100]; core=[k for k,v in act.items() if v.get('gameID')==244759]; sq=[k for k,v in act.items() if v.get('gameID')==244696]
    hit=[e['timestamp'] for e in T['DamageDone','Friendlies'] if e.get('targetID') in bid]; b0,b1=min(hit),max(hit)
    P=C.defaultdict(list); B=[]; CO=C.defaultdict(list); X=C.Counter()
    def mp(e): return e['y']/100,-e['x']/100
    seen=set()
    for (w,s),ev in T.items():
        for e in ev:
            t=e['timestamp']
            if not b0-20000<=t<=b1+2000: continue
            if e.get('sourceID') in sq or e.get('targetID') in sq: X[w,s,e['type'],e.get('abilityGameID')]+=1
            if 'x' not in e or e.get('fake'): continue
            a=e.get('resourceActor'); u=e.get('sourceID') if a==1 else e.get('targetID'); i=(e.get('sourceInstance') if a==1 else e.get('targetInstance')) or 0
            p=(t-b0,)+mp(e)
            if u in pl: P[u].append(p+(100*(e.get('hitPoints') or 0)/max(1,e.get('maxHitPoints') or 1),))
            elif u in bid: B.append(p)
            elif u in core: CO[i].append(p)
    for v in P.values(): v.sort()
    B.sort()
    en=T['Casts','Enemies']; ff=lambda s,ty:[e['timestamp']-b0 for e in en if e.get('abilityGameID')==s and e['type']==ty and b0-2000<=e['timestamp']<=b1+2000]
    st=[(e['timestamp']-b0,e['targetID'],e.get('sourceInstance') or 0,e.get('amount') or 0,e.get('absorbed') or 0,e.get('hitPoints'),e.get('maxHitPoints'),e.get('unmitigatedAmount'))+(mp(e) if 'x' in e else (0,0)) for e in T['DamageTaken','Friendlies'] if e.get('abilityGameID') in (1235641,1235635) and b0<=e['timestamp']<=b1+2000 and e['targetID'] in pl]
    st=[s+(e,) for s,e in zip(st,[e['abilityGameID'] for e in T['DamageTaken','Friendlies'] if e.get('abilityGameID') in (1235641,1235635) and b0<=e['timestamp']<=b1+2000 and e['targetID'] in pl])]
    cs=sorted((e['timestamp']-b0,e['sourceID'],e['type'],str(d['ab'].get(e['abilityGameID'])),e['abilityGameID']) for e in T['Casts','Friendlies'] if e.get('sourceID') in pl and b0-5000<=e['timestamp']<=b1 and not e.get('fake'))
    dmg=[(e['timestamp']-b0,e.get('sourceID'),e.get('targetID') in bid,(e.get('amount') or 0)+(e.get('absorbed') or 0)) for e in T['DamageDone','Friendlies'] if b0-30000<=e['timestamp']<=b1]
    return d['ref'],dict(dur=b1-b0,sp={k:v['spec'].split('-') for k,v in pl.items()},P=dict(P),B=B,CO=dict(CO),beg=ff(1235623,'begincast'),cast=ff(1235623,'cast'),spike=ff(1235783,'cast'),temp=ff(1235656,'cast'),st=st,cs=cs,X=X,dmg=dmg,deaths=[(e['timestamp']-b0,e['targetID']) for e in T['Deaths','Friendlies'] if b0<=e['timestamp']<=b1])
if __name__=='__main__':
    with Pool(6) as p: R=dict(p.map(one,sys.argv[2:],chunksize=1))
    pickle.dump(R,open(sys.argv[1],'wb'))
    for r,o in sorted(R.items()): print(r,round(o['dur']/1000),'squalls',[round(x/1000) for x in o['beg']],[round(x/1000) for x in o['cast']],'strikes',[(round(s[0]/1000,1),o['sp'][s[1]][1],'inst',s[2],s[3],s[4],s[5],s[7],s[10]) for s in o['st']],dict(o['X']) if o['X'] else '')
