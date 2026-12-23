import pickle,collections as C,sys,statistics as st
O=pickle.load(open('ourrows.pkl','rb'))
DUR={498:('DivProt',8),642:('DivShield',8),6940:('Sac',12),31821:('AuraMast',8),97462:('Rally',10),118038:('DbtS',8),108271:('Astral',12),1966:('Feint',6),31224:('Cloak',5),5277:('Evasion',10),386208:('DefStance',30),20594:('Stonefm',8),198103:('EarthEl',60),1022:('BoP',10),108281:('AncGuid',10),23920:('SpRefl',5),212641:('x',1),48707:('AMS',5),55233:('VBlood',10),48792:('IBF',8),49028:('DRW',8),49039:('Lichb',10)}
G={97462,31821}
CDS={498:60,642:300,6940:120,31821:180,97462:180,118038:120,108271:90,1966:15,31224:120,386208:6}
H=[];per={}
lv=lambda k:int(k[2])>4
for k,ev in O.items():
    if not lv(k[0]): continue
    casts=[(t,w,p.get('spell')) for t,w,f,ty,x,y,p in ev if ty=='cast_verified' or ty=='order' and p['state']=='landed' and p.get('reason')!='own' and p['kind'] in('defensive','external','group_cooldown')]
    au=C.defaultdict(list)
    for t,w,f,ty,x,y,p in ev:
        if ty=='aura' and p.get('what') in('apply','remove'): au[w,p.get('spell')].append((t,p['what']))
    def up(w,s,t):
        l=[z for z in au.get((w,s),[]) if z[0]<=t]
        return bool(l) and l[-1][1]=='apply'
    for t,w,f,ty,x,y,p in ev:
        if ty=='taken' and p.get('spell') in(1242887,1297793) and w!='DK' and t>0:
            m=p['max_hp']; cov=sorted({DUR[s][0] for tt,ww,s in casts if s in DUR and (ww==w or s in G) and 0<=t-tt<=DUR[s][1] and s!=6940})
            if up(w,6940,t): cov.append('Sac')
            if up(w,386208,t): cov.append('DefStance')
            ab={int(a.split(':')[0]):100*int(a.split(':')[1])/m for a in (p.get('absorbs') or '').split(',') if a}
            H.append((k[0],t,w,p['spell'],100*p['health_removed']/m,100*p.get('absorbed',0)/m,100*(p['hp']+p['health_removed'])/m,cov,ab,p.get('killed'),p['original']/1e6))
if __name__=='__main__':
    M=[h for h in H if h[3]==1242887]
    for db in('rg','qz'):
      print('=====',db)
      for w in('HP','ARM','ELE','SUB'):
        q=[h for h in M if h[2]==w and h[0].startswith(db)]
        print(w,len(q),'took% med',round(st.median(h[4] for h in q)),'max',round(max(h[4] for h in q)),'abs med',round(st.median(h[5] for h in q)),'killed',sum(bool(h[9]) for h in q),'before<95',sum(h[6]<95 for h in q),'orig med',round(st.median(h[10] for h in q),2))
        cv=C.Counter(c for h in q for c in set(h[7])); print('   covers',dict(cv.most_common())); ab=C.defaultdict(list)
        for h in q:
            for s,v in h[8].items(): ab[s].append(v)
        print('   absorbs',{s:(len(v),round(st.median(v))) for s,v in sorted(ab.items(),key=lambda kv:-sum(kv[1]))[:8]})
        print('   no cover and abs<15:',[(h[0],round(h[1]),round(h[4]),round(h[5]),round(h[6]),'K' if h[9] else '') for h in q if not h[7] and h[5]<15])
