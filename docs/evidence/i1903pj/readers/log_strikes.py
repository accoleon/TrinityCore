import json,glob,collections as C
R='/home/accoleon/wowmidnight/docs/reference/wcl/12825-dungeon-mythic-plus-den-of-nalorakk'
T=('Warrior-Protection','Paladin-Protection','DeathKnight-Blood','DemonHunter-Vengeance','Druid-Guardian','Monk-Brewmaster')
BOSS={'The Hoardmonger','Nalorakk','Sentinel of Winter','Sentinel Fragment','Echo of Nalorakk'}
rows=[]; bysrc=C.defaultdict(C.Counter); byspec=C.Counter(); shoot=C.Counter()
for f in sorted(glob.glob('/home/accoleon/wowmidnight-runtime/evidence/i1903pj/wcl2/*-*.json')):
    r=f.split('/')[-1][:-5]
    try: d=json.load(open(f))
    except Exception as e: print(r,e); continue
    try: ref=json.load(open(f'{R}-{r}.json'))
    except FileNotFoundError: ref=json.load(open(R+'.json'))
    k=d['kills'][0]; hp={}
    n=C.Counter(); ep=[]; last={}; dmg=0; spec=C.Counter()
    for e in k['events']:
        s,t=e['source'],e['target']
        if '#' not in t or '#' in s or s in BOSS: continue
        cls=t.split('#')[0]
        if '-' not in cls: continue
        tank=cls in T; a='shoot' if e['ability']==1246847 else 'melee'; n[a,tank]+=1; bysrc[s,a][tank]+=1
        if ref['keystone']<18: continue
        if not tank:
            dmg+=e.get('amount',0)+e.get('absorbed',0); spec[cls]+=1; byspec[cls]+=1
            key=(s,t); 
            if key in last and e['t_s']-last[key][1]<=6: last[key][1]=e['t_s']
            else: last[key]=[e['t_s'],e['t_s']]; ep.append(last[key])
    sec=sum(b-a+2 for a,b in ep)
    rows.append((ref['keystone'],r,round(k['duration_s']),n['melee',True],n['melee',False],n['shoot',True],n['shoot',False],len(ep),round(sec),round(dmg/1e6,1),dict(spec.most_common(4))))
for r in sorted(rows): print(r)
for k,v in sorted(bysrc.items(),key=lambda x:-x[1][False]): print(k,'tank',v[True],'other',v[False],'%.1f%%'%(100*v[False]/sum(v.values())))
print(byspec.most_common())
