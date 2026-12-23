"""stands.py SETDIR...: each gather's stand, the nearest waiting (alive, not fighting, standing) creature to the tank then, and whether a waiting creature within 45 yd joined unplanned in the next 40 s."""
import pickle,os,sys,math,statistics as st,collections as C
pos=C.defaultdict(list);Ps=[]
for S in sys.argv[1:]:
  for f in sorted(os.listdir(S)):
    if len(f)==6:
      P=pickle.load(open(f'{S}/{f}','rb'));P['S']=S;Ps.append(P)
      for s,g,ff,y,d,x,z in P['ev']:
        if ff=='pull' and y=='engaged' and d['spawn_id'] : pos[d['spawn_id'],d['name']].append((d['x'],d['y'],d['in_pack']))
home={};roam=set()
for k,v in pos.items():
    c=C.Counter((round(a),round(b)) for a,b,i in v);h,n=c.most_common(1)[0]
    e=[a for a in v if (round(a[0]),round(a[1]))==h][0];home[k]=(e[0],e[1])
    if n<=1 and len(v)>2: roam.add(k)
    if n<=len(v)*0.34: roam.add(k)
print('spawns',len(home),'roam',sorted((k,len(pos[k])) for k in roam))
pickle.dump((home,roam),open('home2.pkl','wb'))
rows=[]
for P in Ps:
    dead=set();eng={};plan=set()
    evs=P['ev']
    for i,(s,g,ff,y,d,x,z) in enumerate(evs):
        if ff=='wipe' and y=='wipe': eng={}
        if ff=='pull' and y=='kill' and d['spawn_id']: dead.add(d['spawn_id']);eng.pop(d['spawn_id'],0)
        if ff=='pull' and y=='engaged' and d['spawn_id']: eng[d['spawn_id']]=s
        if ff=='pull' and y=='chain' and d['result']=='stand':
            tx,ty=d['x'],d['y']
            w=sorted((math.hypot(h[0]-tx,h[1]-ty),k) for k,h in home.items() if k[0] not in dead and k[0] not in eng and k not in roam)
            w=[a for a in w if a[0]<45]
            j=[(round(e[0]-s,1),e[4]['spawn_id'],e[4]['name'],e[4]['in_pack']) for e in evs[i:] if e[0]<s+45 and e[2]=='pull' and e[3]=='engaged' and e[4]['spawn_id']]
            near={k[0] for a,k in w}
            jj=[t for t in j if t[1] in near and not t[3]]
            rows.append((w[0][0] if w else 99,P['S'],P['s'],round(s,1),d['kind'],w[0][1] if w else None,len([a for a in w if a[0]<28]),jj[:2]))
rows.sort(key=lambda r:r[0])
for r in rows:
    if r[0]<40: print(f"{r[0]:5.1f}",*r[1:])
print(len(rows))
