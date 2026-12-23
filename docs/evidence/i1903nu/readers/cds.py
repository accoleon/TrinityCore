import pickle,collections as C
S={51052:'AMZ',31821:'AuraM',97462:'Rally',498:'DP',642:'DShield',6940:'Sac',633:'LoH',1022:'BoP',108271:'Astral',198103:'EarthEle',118038:'DbtS',1966:'Feint',31224:'Cloak',5277:'Evas',185311:'Vial',20594:'Stone',48707:'AMS',48792:'IBF',55233:'VampB',49028:'DRW',108281:'AncGuid',108280:'HTT',98008:'SLT',386208:'DefSt',23920:'SpRefl',202168:'ImpV',114052:'Asc',192063:'x',108270:'StoneBulwark',462844:'?',1236616:'pot',207399:'APT',5394:'HST',378081:'NS',443454:'AncSw',2825:'BL',32182:'Hero'}
P=[x for x in pickle.load(open('hoard.pkl','rb')) if x['suf'][0]=='b']
for x in P:
    nm={g:n[:4] for g,n,_ in x['pl']}; S0=[]
    for t,g,f,ty,d,_,_ in x['ev']:
        if f=='damage' and ty=='taken' and d['spell'] in(1235125,1234681) and d['kind']!='periodic' and t<=x['e'] and (not S0 or t-S0[-1]>5000): S0.append(t)
    print('==',x['suf'],x['id'],[round((s-x['o'])/1000) for s in S0])
    for t,g,f,ty,d,_,_ in x['ev']:
        if f=='rotation' and ty in('cast_verified','cast_unverified') and d['spell'] in S and t>=x['o']-2000 and t<=x['e']:
            n=min(S0,key=lambda s:abs(t-s)); r=(t-n)/1000
            x.setdefault('u',C.defaultdict(list))[n].append(f"{nm[g]}:{S[d['spell']]}{r:+.0f}"+(f">{d['target'][:4]}" if d['spell'] in(6940,633,1022) and 'target' in d else ''))
    for s in S0: print('  ',round((s-x['o'])/1000),' '.join(x['u'][s]))
print('LOG')
for r in pickle.load(open('logs.pkl','rb')):
    ab=r['ab']; nmab=lambda i:(ab.get(i) if isinstance(ab.get(i),str) else str(i))
    B=[e['t'] for e in r['bcast'] if e['abilityGameID'] in(1235125,1234681) and e['type']=='cast']
    print('==',r['run'],sorted(r['spec'].values()),[round(b) for b in B]); u=C.defaultdict(list)
    for e in r['cast']:
        if e['type']=='cast' and e['sourceID'] in r['spec'] and (e['abilityGameID'] in S or any(k in nmab(e['abilityGameID']) for k in('Potion','Healthstone','Guidance','Stone Bulwark','Spirit Link','Healing Tide','Barkskin','Survival Instincts','Blur','Darkness','Anti-Magic','Rallying','Earth Elemental','Healing Stream','Storm Stream','Impending','Ignore'))):
            n=min(B,key=lambda s:abs(e['t']-s)); u[n].append(f"{r['spec'][e['sourceID']][:4]}:{S.get(e['abilityGameID'],nmab(e['abilityGameID']))}{e['t']-n:+.0f}"+(f">{r['spec'].get(e.get('targetID'),'-')[:4]}" if e['abilityGameID'] in(6940,633,1022) else ''))
    for b in B: print('  ',round(b),' '.join(u[b]))
