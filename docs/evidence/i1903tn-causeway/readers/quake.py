"""quake.py RAW_DIR PKL...: every strike of Earthquake 1247366 on a member in the logs: how far the member stands from its place at the strike when each later position is known, whether it was in a cast
with a cast time at the strike (finished, or broken off), and the ticks of the ground 1247367 it took."""
import pickle,sys,math,collections as C,statistics as st
D=C.defaultdict(list); casts=C.Counter(); rows=[]; ticks=[]
for f in sys.argv[2:]:
    d=pickle.load(open(f,'rb')); raw=pickle.load(open(f'{sys.argv[1]}/{d["name"]}.pkl','rb')); pl=raw['pl']; ab=raw['ab']; s=lambda e:(e['timestamp']-raw['zero'])/1000
    pos=C.defaultdict(list)
    for k in (('Casts','Friendlies'),('DamageTaken','Friendlies'),('Healing','Friendlies'),('DamageDone','Friendlies')):
        for e in raw['T'][k]:
            if 'x' not in e: continue
            who=e['sourceID'] if e.get('resourceActor')==1 else e.get('targetID')
            if who in pl: pos[who].append((s(e),e['x']/100,e['y']/100))
    for v in pos.values(): v.sort()
    cs=C.defaultdict(list)
    for e in raw['T']['Casts','Friendlies']:
        if e['sourceID'] in pl: cs[e['sourceID']].append((s(e),e['type'],e['abilityGameID']))
    tk=[(s(e),e['targetID'],(e.get('amount') or 0)+(e.get('absorbed') or 0),e.get('x'),e.get('y')) for e in raw['T']['DamageTaken','Friendlies'] if e['abilityGameID']==1247367]
    gain=[(s(e),e['targetID'],e['type']) for e in raw['T']['Debuffs','Friendlies'] if e.get('abilityGameID')==1247367 and e['type'] in('applydebuff','removedebuff')]
    seen={}
    for e in raw['T']['DamageTaken','Friendlies']:
        if e['abilityGameID']!=1247366 or 'x' not in e: continue
        t,w=s(e),e['targetID']
        if t-seen.get(w,-9)<3: continue
        seen[w]=t; x0,y0=e['x']/100,e['y']/100
        ps=[(q-t,math.dist((x0,y0),(x,y))) for q,x,y in pos[w] if -3<=q-t<=4]
        open_=[c for c in cs[w] if t-3<=c[0]<=t and c[1]=='begincast']; state='none'; sp=''; left=None
        if open_:
            b=open_[-1]; done=[c for c in cs[w] if c[2]==b[2] and c[1]=='cast' and c[0]>b[0]]
            nxt=[c for c in cs[w] if c[0]>b[0]+.02]
            sp=ab.get(b[2])
            if done and done[0][0]<=t: state='none'
            elif done and done[0]==nxt[0] and done[0][0]-t<2.6: state='finished'; left=done[0][0]-t
            else: state='broken'
        casts[state]+=1
        for h in (0.5,1.0,1.5,2.0):
            q=[p for p in ps if abs(p[0]-h)<=.25]
            if q: D[state,h].append(min(q,key=lambda p:abs(p[0]-h))[1])
        g=[(round(a-t,2),b[:5]) for a,b1,b in gain if b1==w and -0.2<=a-t<=5]
        k=[(round(a-t,2),am) for a,b,am,_,_ in tk if b==w and 0<=a-t<=6]
        rows.append((d['name'],round(t,1),pl[w]['spec'],state,sp,left and round(left,2),[(round(a,2),round(b,1)) for a,b in ps if a>=0][:12],g,k))
print('strikes',sum(casts.values()),dict(casts))
for k,v in sorted(D.items()): print(k,len(v),'median yd',round(st.median(v),1),'least',round(min(v),1),'under 7.5:',sum(x<7.5 for x in v))
for r in rows:
    if r[3]!='none' or r[8]: print(r)
print('aura gains',C.Counter(len(r[7])>0 for r in rows)); print('aura lengths',sorted(r[7][1][0]-r[7][0][0] for r in rows if len(r[7])>1)[-30:]); print('gain after strike',sorted(r[7][0][0] for r in rows if r[7])[:200:8])
