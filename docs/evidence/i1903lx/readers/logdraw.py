from gaps import *
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')
tot=C.Counter(); lag=[]; eq=C.Counter()
for rid in ('26968381','26582959','26019547','26976463','27177711','27217303','27263458','27596246'):
    try: rf=mpc.resolve_ref(rid,cache)
    except mpc.Fail:
        d=json.load(open(ROOT/f'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk/{rid}.json')); rf=mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}",cache)
    pl=rf.players(); end=rf.fs(rf.end_ms); act,ab=rf.master(); dm=mpc.ref_player_damage(rf,0,end)
    tk=[g for g,i in pl.items() if i['role']=='tank'][0]; first={}
    for x in dm[tk]: first.setdefault(x[5],x[0])
    for g in mpc.ref_gathers(rf,8):
        if not g['stand']: continue
        a,b=g['contact'],g['stand']
        if not 4<b-a<40: continue
        tf=min([x[0] for x in dm[tk] if x[0]>=a-1],default=a)
        for p,i in pl.items():
            sp=i['spec'].split('-')[-1]
            if sp not in GCD: continue
            v=[x for x in dm[p] if a<=x[0]<b and not x[3]]
            for x in v:
                s=first.get(x[5]); k='struck by the tank before' if s is not None and s<=x[0] else 'not struck by the tank'
                tot[k]+=1
                if s is not None and s<=x[0] : tot['  within 1 s' if x[0]-s<1 else '  1-3 s' if x[0]-s<3 else '  3-10 s' if x[0]-s<10 else '  over 10 s']+=1
            if v: lag.append((sp,round(v[0][0]-tf,1),round(b-a)))
    for kind in('Debuffs','DamageTaken'):
        for e in rf.events(kind,'Friendlies',0,end,check=False):
            n=(ab.get(e.get('abilityGameID')) or {}); n=n.get('name') if isinstance(n,dict) else n
            if n and 'arthquake' in str(n): eq[rid,kind,e['type'],e['abilityGameID']]+=1
print(tot); print('dealer first hit after the tank first strike:',sorted(l[1] for l in lag)); print(eq)
