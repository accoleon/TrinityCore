# every member killed by Harsh Winds 1252825: its last shelter order (kind, time given against the wind, way, wait), whether it was in shelter when the wind
# began, how far from its spot at the wind's start and at death, entombed (1241464 ticks) from the order on, its health at the wind's start, wind ticks taken, other damage
# usage: winddeaths.py <sqlite> <run_id>
import sqlite3,json,sys,collections
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=int(sys.argv[2]); nm=dict(c.execute('select guid,name from bot'))
def ev(g,a,b,w): return [(t,x,y,ty,json.loads(p or '{}')) for t,x,y,ty,p in c.execute(f"select t,x,y,type,payload from event where run_id=? and guid=? and t between ? and ? and {w} order by t,id",(R,g,a,b))]
kill=c.execute("select t,guid,x,y from event where run_id=? and feature='damage' and type='taken' and json_extract(payload,'$.spell')=1252825 and json_extract(payload,'$.killed') order by t",(R,)).fetchall()
C=collections.Counter(); D=collections.defaultdict(list)
for t,g,x,y in kill:
    dmg=ev(g,t-20000,t,"feature='damage' and type='taken'"); W=[r for r in dmg if r[4]['spell']==1252825]
    # the wind's first tick of this wind
    w0=W[-1][0]
    for r in reversed(W):
        if w0-r[0]>2500: break
        w0=r[0]
    holds=ev(g,t-14000,t,"feature='shelter' and type='hold'"); h=holds[-1] if holds else None; ws=h[0] if h else w0
    od=[r for r in ev(g,t-30000,t,"feature='controller' and type='order'") if r[4].get('kind')=='shelter']
    issued=[r for r in od if r[4]['state']=='issued']; o=issued[-1] if issued else None
    arr=ev(g,ws-20000,t,"feature='shelter' and type='arrive'")
    tomb=[r for r in dmg if r[4]['spell']==1241464 and r[0]>=ws-9000]
    P=ev(g,ws-12000,t,"x is not null"); at=lambda q:[r for r in P if r[0]<=q][-1][1:3] if [r for r in P if r[0]<=q] else (x,y)
    yd=lambda a,b:round(((a[0]-b[0])**2+(a[1]-b[1])**2)**.5)
    sp=(o[4]['spot_x'],o[4]['spot_y']) if o else None
    hpq=[r for r in dmg if r[0]<=ws+600]; hp=round(hpq[-1][4]['hp']/hpq[-1][4]['max_hp']*100) if hpq else 100
    hv=h[4] if h else {}
    mv=ev(g,ws-6000,t,"feature='owner' and type='refused'"); ref=collections.Counter(r[4].get('owner') for r in mv if 'shelter' in str(r[4].get('caller')))
    if not o: k='no order'
    elif o[4]['wait']: k='waits for a hazard on the shelter'
    elif hv.get('sheltered'): k='in shelter at the start, left it'
    elif tomb and max(r[0] for r in tomb)>=ws-2500: k='entombed'
    else: k='walk: '+str(hv.get('why'))
    C[k]+=1
    D[k].append(f"{nm[g][:4]}{nm[g][-2:]} hold={hv.get('why','sheltered' if hv.get('sheltered') else '-')} order {((o[0]-ws)/1000) if o else 0:+.1f}s via {o and o[4]['via']} eta {o and round(o[4]['eta_ms']/1000,1)} spot {yd(at(ws),sp) if sp else '-'}yd at start {yd((x,y),sp) if sp else '-'}yd at death; arrived {len(arr)>0}; tomb ticks {[round((r[0]-ws)/1000) for r in tomb]}; hp {hp}; died {(t-ws)/1000:+.1f}s wind ticks {len([1 for r in W if r[0]>=ws-500])} other % {round(sum(r[4]['damage']/r[4]['max_hp']*100 for r in dmg if r[0]>=ws and r[4]['spell']!=1252825))} refused {dict(ref)} fight {hv.get('fighting')}/{hv.get('victim')}")
print(len(kill),'deaths')
for k,n in C.most_common():
    print(n,k)
    for l in D[k]: print('    ',l)
