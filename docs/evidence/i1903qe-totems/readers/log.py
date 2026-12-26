import pickle,collections as C,statistics as S,math,sys
REFS=('24460440','23351536','23320902','24953478','26582959','26019547','27677950')
key=lambda e,w:(e.get(w+'ID'),e.get(w+'Instance',0))
def q(v):
    v=sorted(v); n=len(v)
    return '-' if not n else '%.3g/%.3g/%.3g (n%d)'%(v[int(.1*(n-1))],S.median(v),v[int(.9*(n-1))],n)
TOT={'magma':(248666,1246820,1246825,245143),'volatile':(272074,1309925,1309931,244889)}
if __name__!="__main__": REFS_RUN=()
else: REFS_RUN=REFS
A=C.defaultdict(list)
for x in REFS_RUN:
    d=pickle.load(open(f'log-{x}.pkl','rb')); T=d['T']; act=d['act']; pl=d['pl']; fs=lambda e:(e['timestamp']-d['zero'])/1000
    gid=lambda i:(act.get(i) or {}).get('gameID')
    dt=T['DamageTaken','Friendlies']; dd=T['DamageDone','Friendlies']; ec=T['Casts','Enemies']; de=T['Deaths','Enemies']
    for n,(tot,cast,hit,own) in TOT.items():
        cs=[(fs(e),e['type'],key(e,'source')) for e in ec if e.get('abilityGameID')==cast]
        beg=[c for c in cs if c[1]=='begincast']; don=[c for c in cs if c[1]=='cast']
        kicks=[e for e in T['Interrupts','Friendlies'] if e.get('extraAbilityGameID')==cast]
        H=C.defaultdict(list)
        for e in dt:
            if e.get('abilityGameID')==hit and e.get('targetID') in pl: H[key(e,'source')].append((fs(e),e['targetID'],(e.get('amount')or 0)+(e.get('absorbed')or 0),e.get('maxHitPoints')))
        D=C.defaultdict(list)
        for e in dd:
            if gid(e.get('targetID'))==tot: D[key(e,'target')].append((fs(e),e.get('amount',0),e.get('absorbed',0),e.get('overkill'),e.get('maxHitPoints'),e.get('hitPoints'),e.get('abilityGameID')))
        dead={key(e,'target'):fs(e) for e in de if gid(e.get('targetID'))==tot}
        first={}; last={}; own_dmg=C.defaultdict(list)
        for e in dd:
            if gid(e.get('targetID'))==own: k=key(e,'target'); first.setdefault(k,fs(e)); last[k]=fs(e)
        ownd={key(e,'target'):fs(e) for e in de if gid(e.get('targetID'))==own}
        tk=set(H)|set(D)|set(dead)
        print(x,n,'casters',len(first),'begin',len(beg),'done',len(don),'kicked',len(kicks),'totems seen',len(tk),'dead',len(dead),'strikes',sum(map(len,H.values())),'caster life',q([ownd.get(k,last[k])-first[k] for k in first]))
        sp=C.defaultdict(list)
        for c in don: sp[c[2]].append(c[0])
        for k,v in sp.items():
            if k in first: A[n,'first cast s'].append(v[0]-first[k])
            A[n,'recast s']+= [b-a for a,b in zip(v,v[1:])]
        for k in first:
            life=ownd.get(k,last[k])-first[k]; A[n,'caster life'].append(life); A[n,'casts/min'].append(60*len(sp.get(k,[]))/life if life>5 else 0); A[n,'casts/caster'].append(len(sp.get(k,[])))
        usedc=sorted(c[0] for c in don); 
        for k in sorted(tk,key=lambda k:min([h[0] for h in H.get(k,[])]+[z[0] for z in D.get(k,[])]+([dead[k]] if k in dead else []))):
            t0=min([h[0] for h in H.get(k,[])]+[z[0] for z in D.get(k,[])]+([dead[k]] if k in dead else []))
            c=[u for u in usedc if u<=t0+.05]; c=c[-1] if c else None
            end=dead.get(k) or max([h[0] for h in H.get(k,[])]+[z[0] for z in D.get(k,[])])
            life=end-c if c is not None else None
            h=sorted(H.get(k,[])); w=C.Counter(round(z[0],2) for z in h)
            if life is not None and life<40: A[n,'totem life'].append(life)
            A[n,'strikes/totem'].append(len(h)); A[n,'gap']+= [b[0]-a[0] for a,b in zip(h,h[1:])]
            A[n,'first strike after cast']+= [h[0][0]-c] if h and c is not None else []
            A[n,'max hp']+= [z[4] for z in D.get(k,[]) if z[4]]; A[n,'damage on totem'].append(sum((z[1]or 0)+(z[2]or 0) for z in D.get(k,[]))); A[n,'hits on totem'].append(len(D.get(k,[])))
            A[n,'first hit after cast']+= [min(z[0] for z in D[k])-c] if k in D and c is not None else []
            A[n,'targets per totem'].append(len({z[1] for z in h})); 
            for z in h: A[n,'role '+pl[z[1]]['role']].append(1)
            if '-v' in sys.argv: print('   totem',k,'cast %s'%c,'life',life,'strikes',len(h),'hits taken',len(D.get(k,[])),'by',C.Counter(d['ab'].get(z[6]) for z in D.get(k,[])).most_common(4),'maxhp',{z[4] for z in D.get(k,[])},'dead',k in dead)
for k,v in A.items(): print(k,q(v),'sum %.0f'%sum(v))
