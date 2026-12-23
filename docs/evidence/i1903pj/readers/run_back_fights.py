import json,pickle,glob,collections as C,math
R='/home/accoleon/wowmidnight-runtime/evidence/i1903pj/pk/'
E=json.load(open(R+'../eps2.json')); by=C.defaultdict(list)
for o in E:
    if o['cause'][0]=='2': by[o['key']].append(o)
S=C.Counter();rows=[]
for k,os in sorted(by.items()):
    P=pickle.load(open(R+k+'.pkl','rb')); m=P['mem']; ev=P['ev']; dd=C.Counter(e[1] for e in ev if (e[2],e[3])==('damage','done'))
    T=max([g for g in m if m[g] in('Blood','Brewmaster')],key=lambda g:dd[g])
    for o in os:
        run=False; alive_t=True; fights=[]; pos=None; mp=None; last_t_fight=-99
        for e in ev:
            if e[0]>o['t0']: break
            w=m.get(e[1])
            if e[1]==T:
                if e[5]: pos=(e[5],e[6])
                if (e[2],e[3])==('damage','taken') and e[4].get('source_entry') and e[4].get('damage'): last_t_fight=e[0]
            if w==o['who'] and dd[e[1]]>100:
                if e[5]: mp=(e[5],e[6])
                if (e[2],e[3])==('death','revived'): rv=(e[0],e[5],e[6])
                if (e[2],e[3])==('recovery','call') and e[4]['call']=='release': run='rel'
                if (e[2],e[3])==('recovery','arrived'): run=False
        if run:
            # start of the member's fight on the way
            st=None
            for e in reversed([x for x in ev if o['t0']-90<x[0]<=o['t0'] and dd[x[1]]>100 and x[1]!=T and (x[2],x[3])==('damage','taken') and x[4].get('source_entry')]):
                if st is None or st-e[0]<=12: st=e[0]
                else: break
            d=math.dist(pos,mp) if pos and mp else -1
            arrive=(st or o['t0'])+max(0,d-25)*1.25/7.0
            cls='on the way back, tank fights itself' if o['t0']-last_t_fight<6 else ('on the way back, tank there in time' if arrive<o['t1'] else 'on the way back, tank too late')
        else: cls='other'
        S[cls,'n']+=1;S[cls,'sec']+=o['t1']-o['t0']+2;S[cls,'dmg']+=o['dmg'];S[cls,'died']+=o['died']
        if o['died'] or o['dmg']>1: rows.append((k,o['t0'],o['t1'],o['c'],o['who'],round(o['dmg'],2),o['died'],cls,run and round(d),run and round(arrive,1)))
for r in rows: print(r)
for c in sorted({a for a,b in S}): print(c,{b:round(S[c,b]/24,2) if b!='n' and b!='died' else S[c,b] for b in('n','sec','dmg','died')})
