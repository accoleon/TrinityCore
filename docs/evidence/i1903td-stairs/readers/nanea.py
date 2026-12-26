"""nanea.py PKL...: Loa Speaker Nanea's fight per key: length, damage a second on her and on her totems, the totems' lives, seconds each long cooldown went out from her pull, and the party's Heroism."""
import pickle,sys,collections as C
W={32182:'Heroism',107574:'Avatar',167105:'Smash',121471:'Blades',114050:'Ascend',191634:'Storm',49028:'DRW',227847:'Bladestorm',446035:'Bladest',1236616:'Pot',1297761:'Trk',1295132:'Trk2',280719:'SecTech',79206:'SWG',191634:'Stormk',1236994:'Pot2'}
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); a=d['a']; n=[x for x in d['cr'].values() if x['name']=='Loa Speaker Nanea']
    if not n: continue
    s,e=n[0]['first'],max(x['last'] for x in n)
    if e-s>200: continue
    dm=sum(sum(x['dmg'].values()) for x in n); by=C.Counter()
    for x in n: by.update(x['dmg'])
    tot=[x for x in d['cr'].values() if x['name'].endswith('Totem') and s<=x['first']<=e]; ot=C.Counter()
    for x in tot: ot.update(x['dmg'])
    oth=[x for x in d['cr'].values() if x['name']!='Loa Speaker Nanea' and not x['name'].endswith('Totem') and x['first']<e and (x['dead'] or x['last'])>s]
    print(f"{d['name'][-3:]} {e-s:5.0f} s, she lost {dm/1e6:.1f} M at {dm/1e6/(e-s):.2f} M/s | totems {len(tot)}: {sum(ot.values())/1e6:.1f} M, mean life {sum((x['dead'] or x['last'])-x['first'] for x in tot)/max(1,len(tot)):.1f} | others {[(x['name'][:12],round(x['first']-s),round((x['dead'] or x['last'])-s)) for x in oth][:5]}")
    print('     a member on her/s:',' '.join(f"{m[:5]} {v/1e3/(e-s):.0f}k" for m,v in by.most_common()),'| on totems:',' '.join(f"{m[:5]} {v/1e6:.1f}M" for m,v in ot.most_common()))
    if d['side']=='ours':
        q=[]
        for t,m,ff,y,p in d['rows']:
            if y in('cast_verified','cast_unverified') and p.get('spell') in W and s-45<=t<=e: q.append(f"{W[p['spell']]}@{t-s:.0f}")
        print('     ',' '.join(q))
