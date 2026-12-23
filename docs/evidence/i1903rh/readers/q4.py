import pickle,collections,statistics as st
X=pickle.load(open('norm.pkl','rb'))
from plan import role
from norm import bell,TH,SP
NM={19750:'FlashLight',82326:'HolyLight',85673:'WoG',85222:'LoD',20473:'HShock',275773:'Judgment',35395:'CrusStrike',4987:'Cleanse',114165:'HolyPrism',415091:'ShotR',53600:'ShotR',375576:'Toll',31884:'Wings',216331:'AvCrus',498:'DivProt',633:'LoH',388007:'BoSummer',31821:'AM',6940:'Sac',1022:'BoP',642:'Bubble',432472:'SacWeapon',432459:'Bulwark',26573:'Conse',24275:'HoW',156322:'EternalFl',183998:'LotM',200652:'Tyr',148039:'BoF',53563:'BoL',156910:'BoFaith',1291894:'Vessel'}
G=collections.defaultdict(list); C=collections.defaultdict(collections.Counter); n=collections.Counter(); H=collections.defaultdict(collections.Counter); O=collections.defaultdict(collections.Counter)
for q in X:
    B=bell(q)
    for i,b in enumerate(B):
        if i==0 or any(b-40<t<b+3 for t,m in q['death']): continue
        w=[h for h in q['heal'] if b-20<h['t']<b-.05]; mx=q['mx']
        hol=[h for h in w if h['by']=='Holy']
        pct=lambda h:(h['amt']+(h.get('ab') or 0))/mx[h['m']]*100
        four=sum(pct(h) for h in hol if h['m']!='Blood'); tank=sum(pct(h) for h in hol if h['m']=='Blood')
        self=sum(pct(h) for h in w if h['by']!='Holy' and h['by']==h['m'] and h['m']!='Blood'); oth=sum(pct(h) for h in w if h['by']!='Holy' and h['by']!=h['m'] and h['m']!='Blood')
        raw=sum(h['amt']+h['over']+(h.get('ab') or 0) for h in hol); ov=sum(h['over'] for h in hol)
        dmg=sum((e['dmg']+e['ab']+e['over'])/mx[e['m']]*100 for e in q['taken'] if b-20<e['t']<b-.05 and e['m']!='Blood'); dt=sum((e['dmg']+e['ab']+e['over'])/mx[e['m']]*100 for e in q['taken'] if b-20<e['t']<b-.05 and e['m']=='Blood')
        cs=[c for c in q['cast'] if c['m']=='Holy' and b-20<c['t']<b]
        hp=[min(100,(e['hp']+e['dmg'])/e['mx']*100) for e in q['taken'] if e['s'] in(1234681,1235125) and not e['tick'] and abs(e['t']-b)<.6 and e['m']!='Blood' and e['mx'] and e['dmg']+e['ab']>0]
        G[q['src']].append((four,tank,self,oth,raw/20/1e3,ov/max(raw,1)*100,dmg,dt,len(cs),min(hp) if hp else 100, st.mean(hp) if hp else 100))
        n[q['src']]+=1
        for c in cs: C[q['src']][NM.get(c['s'],c['s'])]+=1
        for h in hol: H[q['src']][h['s']]+=(h['amt']+(h.get('ab') or 0))/1e6; O[q['src']][h['s']]+=h['over']/1e6
L=('four%','tank%','self%','other%','rawHPSk','over%','dmg4%','dmgT%','casts','minhp','meanhp')
for s in('log','ours'): print(s,n[s],{l:round(st.mean(x[i] for x in G[s]),1) for i,l in enumerate(L)})
for s in('log','ours'):
    print(s,'casts per 20s',{k:round(v/n[s],2) for k,v in C[s].most_common(26)}); print('  heal M per window',{k:(round(v/n[s],2),round(O[s][k]/n[s],2)) for k,v in H[s].most_common(16)})
