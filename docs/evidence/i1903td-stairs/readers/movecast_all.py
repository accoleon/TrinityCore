"""movecast_all.py RAW.pkl...: over whole logs, every creature spell with a cast time over 0.8 s: how far its caster moves between begin and end, beside the Movement interrupt flag of the spell."""
import pickle,sys,math,collections as C,json,subprocess,bisect
W='/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'
g=C.defaultdict(list)
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); T=d['T']; act=d['act']; pl=d['pl']; ab=d['ab']
    pos=C.defaultdict(list)
    for e in T['DamageDone','Friendlies']:
        if e.get('resourceActor')==2 and e.get('targetID') not in pl and 'x' in e: pos[e['targetID'],e.get('targetInstance') or 0].append((e['timestamp']/1000,e['x']/100,e['y']/100))
    for v in pos.values(): v.sort()
    beg={}
    for e in T['Casts','Enemies']:
        k=(e['sourceID'],e.get('sourceInstance') or 0,e['abilityGameID']); t=e['timestamp']/1000
        if e['type']=='begincast': beg[k]=(t,e.get('targetID')==e['sourceID'] or e.get('targetID') in(None,-1))
        elif e['type']=='cast' and k in beg:
            b,own=beg.pop(k); v=pos.get(k[:2])
            if not v or not .8<t-b<12: continue
            L=v[bisect.bisect_left(v,(b+.15,)):bisect.bisect_right(v,(t,))]
            if len(L)>1 and L[-1][0]-L[0][0]>.5*(t-b): g[(k[2],(ab.get(k[2]) or {}).get('name') if isinstance(ab.get(k[2]),dict) else str(ab.get(k[2])),(act.get(k[0]) or {}).get('name'),own)].append(math.dist(L[0][1:],L[-1][1:]))
for (i,n,c,own),v in sorted(g.items(),key=lambda q:-len(q[1])):
    if len(v)<3: continue
    r=json.loads(subprocess.run([W,'--json','find','SpellInterrupts','--where',f'SpellID={i}'],capture_output=True,text=True).stdout or '[]')
    r=r if isinstance(r,list) else r.get('rows',[])
    fl=[q.get('fields',q).get('InterruptFlags') for q in r]; v.sort()
    print(('MOVEFLAG' if any((z or 0)&1 for z in fl) else 'noflag  '),i,n,'by',c,'untargeted' if own else 'targeted','casts',len(v),'moved >2yd %.2f'%(sum(z>2 for z in v)/len(v)),'p90 %.1f max %.1f'%(v[int(.9*len(v))],v[-1]))
