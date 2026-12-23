"""far_casters.py [--rows]: over the eight keys, each stretch in which an Earthwhisper Tender 241814 fights 12 yd or more beyond its body from the tank and does not walk, while the tank stands (a chained gather's
`stand_pack` rows): its length, whether an escort order was open or issued in it, the dealers' distance and the spawns nobody had pulled on the straight way (their places at rest, 20 yd round each)."""
import sqlite3, json, pickle, glob, math, sys, bisect, collections as C
W='/home/accoleon/wowmidnight-runtime/evidence/i1903np/'; ENT=241814; T=__file__.rsplit('/docs/evidence',1)[0]
c=sqlite3.connect(f'file:{W}bots-events.sqlite?mode=ro',uri=True); SP={}
for l in open(T+'/docs/evidence/i1903ky/spawns.tsv'):
    a=l.rstrip('\n').split('\t')
    if a[0].isdigit() and int(a[1]) in(241808,241809,241813,241814,241816,241872,241874,241876,241911,245139,245143,245145,245146,245190,245855,241869,245752): SP[int(a[0])]=(int(a[1]),float(a[3]),float(a[4]))
R=C.defaultdict(list)
for t,y,p in c.execute("select t,type,payload from event where run_id=3 and subsystem='Group' and type in('stand_pack','order','engaged','kill','kick_unassigned') order by t,id"):
    if y=='order' and '"escort"' not in p: continue
    j=json.loads(p); R[j.get('instance_id') or ('p',j.get('party'))].append((t,y,j))
tot=C.Counter(); sec=C.Counter()
for fn in sorted(glob.glob(W+'w/ours_*.pkl')):
    P=pickle.load(open(fn,'rb')); f=lambda t:(t-P['t0'])/1e3; g=int(P['group'].split('-')[-1],16); ev=[(f(t),y,j) for t,y,j in R[P['inst']]]; esc=[(f(t),j) for t,y,j in R['p',g]]
    pulled={}
    for t,y,j in ev:
        if y in('engaged','kill') and j.get('spawn_id'): pulled.setdefault(j['spawn_id'],t)
    runs=[]
    for t,y,j in ev:
        if y!='stand_pack' or j['tank_moving'] and not j['stand']: continue
        for u in j['units'].split(';'):
            u=u.split(':')
            if u[0]!=str(ENT): continue
            x,z=float(u[1]),float(u[2]); d=math.hypot(x-j['tank_x'],z-j['tank_y'])-1.5
            if d<=12: continue
            r=next((r for r in runs if r['b']>=t-2.5 and math.hypot(r['x']-x,r['y']-z)<9 and r['last']!=t),None)
            if r: r.update(b=t,x=x,y=z,last=t); r['d'].append(d)
            else: runs.append(dict(a=t,b=t,x=x,y=z,last=t,d=[d],tx=j['tank_x'],ty=j['tank_y']))
    for r in runs:
        if r['b']-r['a']<4: continue
        o=[j['bot'][:4]+' '+j['state']+(':'+j['reason'] if j['reason'] else '') for t,j in esc if r['a']-6<=t<=r['b'] and j['target_entry']==ENT and j['state'] in('issued','refused','cancelled')]
        first=next((t for t,j in esc if r['a']-6<=t<=r['b'] and j['target_entry']==ENT and j['state']=='issued' and (any(q['a']<t<q['b'] for q in runs))),None); late=max(0,(first if first else r['b'])-r['a'])
        way=[]
        for s,(e,x,y) in SP.items():
            if pulled.get(s,1e9)>r['a']:
                ax,ay,bx,by=r['tx'],r['ty'],r['x'],r['y']; k=max(0,min(1,((x-ax)*(bx-ax)+(y-ay)*(by-ay))/max(1e-6,(bx-ax)**2+(by-ay)**2))); m=math.dist((x,y),(ax+k*(bx-ax),ay+k*(by-ay)))
                if m<20: way.append('%d:%d@%d'%(s,e,m))
        issued=any('issued' in x for x in o); K='escort' if issued else 'none, unpulled on the way' if way else 'none, way open'
        tot[K]+=1; sec[K]+=r['b']-r['a']; sec['before the first escort']+=late
        if '--rows' in sys.argv: print(P['key'],'%.0f-%.0f s'%(r['a'],r['b']),'yd %d-%d'%(min(r['d']),max(r['d'])),K,'first after %.0f s'%late,'|',', '.join(o[:6]),'|',' '.join(way[:5]))
print('stretches of 4 s and more',dict(tot),'seconds',{k:round(v) for k,v in sec.items()})
