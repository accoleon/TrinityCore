"""joins.py SETDIR...: every spawned creature that joined a fight outside the committed pack: the nearest member at its place, what struck it, the rune weapon, and the deaths of the next 30 s."""
import pickle,os,sys,math,bisect,collections as C
home,roam=pickle.load(open('/tmp/qe/home2.pkl','rb'))
BOSS={241812,246404,244100}
BOSSN={'The Hoardmonger','Nalorakk','Sentinel of Winter','Loa Speaker Nanea'}
for S in sys.argv[1:]:
  for f in sorted(os.listdir(S)):
    if len(f)!=6: continue
    P=pickle.load(open(f'{S}/{f}','rb'));m=P['mem'];ev=P['ev']
    tr=C.defaultdict(lambda:([],[]))
    for s,g,ff,y,d,x,z in ev:
        if g in m and x is not None: tr[g][0].append(s);tr[g][1].append((x,z))
    def at(g,t):
        T,X=tr[g];i=bisect.bisect_left(T,t)
        if i==0:return X[0]
        if i==len(T):return X[-1]
        a=(t-T[i-1])/max(T[i]-T[i-1],1e-3);return(X[i-1][0]+a*(X[i][0]-X[i-1][0]),X[i-1][1]+a*(X[i][1]-X[i-1][1]))
    D=[(s,m[g]) for s,g,ff,y,d,x,z in ev if (ff,y)==('death','died') and g in m]
    W=[s for s,g,ff,y,d,x,z in ev if (ff,y)==('wipe','wipe')]
    drw=[s for s,g,ff,y,d,x,z in ev if (ff,y)==('rotation','cast_verified') and str(d.get('spell'))=='49028']
    first={};ah=C.defaultdict(list);chain=[]
    for s,g,ff,y,d,x,z in ev:
        if (ff,y)==('damage','done'): first.setdefault(d['target_guid'],(s,m.get(g),d['spell'],d['kind']))
        if (ff,y)==('pull','area_hit'): ah[d['target_guid']].append((s,d['spell'],d['caster']))
    gr=[]
    for i,(s,g,ff,y,d,x,z) in enumerate(ev):
        if ff=='pull' and y=='engaged' and not d['in_pack'] and d['spawn_id'] and d['name'] not in BOSSN:
            if gr and s-gr[-1][0]<1.0: gr[-1][1].append(d)
            else: gr.append((s,[d],i))
    print('##',S,P['s'],'+%d'%P['lv'],P['route'],'wipes',[round(w) for w in W])
    for s,ds,i in gr:
        # state just before
        last=[(round(e[0],1),e[3],e[4].get('result'),e[4].get('kind') or e[4].get('why') or '') for e in ev[max(0,i-4000):i] if e[2]=='pull' and e[3] in('chain','pull','walk_plan') and e[4].get('result') in('stand','gathered','begin','pulling','cleared','planned','ended','regroup','goes_on')][-3:]
        best=[]
        for d in ds:
            hx,hy=home.get((d['spawn_id'],d['name']),(d['x'],d['y'])) if (d['spawn_id'],d['name']) not in roam else (d['x'],d['y'])
            for t in (0,0.5,1,1.5,2,2.5):
                for g in m:
                    px,py=at(g,s-t);best.append((math.hypot(px-hx,py-hy),m[g],t,d['spawn_id']))
        b=min(best)
        fs=[first[d['guid']] for d in ds if d['guid'] in first and first[d['guid']][0]<=s+0.05]
        aa=[a for d in ds for a in ah.get(d['guid'],[]) if abs(a[0]-s)<4]
        dd=[(round(t-s,1),n) for t,n in D if s<=t<=s+30];w=[round(q-s) for q in W if 0<=q-s<90]
        dr=[s-t for t in drw if t<=s]
        print(f"{s:7.1f} n={len(ds)} {ds[0]['name']}:{ds[0]['spawn_id']} moved{math.hypot(ds[0]['x']-home.get((ds[0]['spawn_id'],ds[0]['name']),(ds[0]['x'],0))[0],ds[0]['y']-home.get((ds[0]['spawn_id'],ds[0]['name']),(0,ds[0]['y']))[1]):.0f} near {b[0]:.1f} {b[1]}@-{b[2]} struck {[(round(q[0]-s,2),q[1],q[2],q[3]) for q in sorted(fs)[:1]]} area {[(round(a[0]-s,1),a[1],a[2][:4]) for a in aa][:2]} drw {min(dr) if dr else -1:.1f} dead30 {dd} wipe {w} | {last}")
