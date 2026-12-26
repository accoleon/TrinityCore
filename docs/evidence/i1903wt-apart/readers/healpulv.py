"""healpulv.py logs|SET...: healers in the 12 yd (and 1.5 yd reach) circle of a Pulverize 1240280 as its cast begins: seconds before the landing they are out, casts begun in the circle, by cast time or instant, and the hits."""
import sys,pickle,glob,math,json,collections as C,statistics as st
sys.path.insert(0,'r');from apart import at
INST={'Word of Glory','Holy Shock','Eternal Flame','Light of Dawn','Divine Toll','Judgment','Crusader Strike','Hammer of Wrath','Shield of the Righteous','Consecration','Riptide','Lifebloom','Rejuvenation','Swiftmend','Renewing Mist','Penance','Power Word: Shield','Beacon of Virtue','Holy Prism','Avenging Wrath','Avenging Crusader','Blessing of Freedom','Holy Bulwark','Sacred Weapon','Divine Protection','Lay on Hands','Hand of Divinity'}
R=C.Counter();out=[];sp=C.Counter();sp2=C.Counter();hit=0;cl=[]
for p in sorted(glob.glob('logs/log-*.pkl')):
    S=pickle.load(open(p,'rb'));h=S['healer'];ks={}
    A=[e for e in S['enemy'] if e[2]==1240280 and e[4]==241869]
    P=S['pos'];K={u:[x[0] for x in v] for u,v in P.items()}
    for b in [e for e in A if e[1]=='begin']:
        land=next((e[0] for e in A if e[1]=='cast' and 0<e[0]-b[0]<6),None)
        if land is None: R['stopped']+=1;continue
        a=at(P.get(b[3],[]),K.get(b[3],[]),b[0]);q=at(P.get(h,[]),K.get(h,[]),b[0])
        if not a or not q: R['no place']+=1;continue
        d=math.dist(a[:2],q[:2]);H=[(r[5]+(r[6] or 0))*100/max(1,r[9] or 1) for r in S['taken'] if r[1]==h and r[4]==1240280 and abs(r[0]-land)<1]
        if d>13.5: R['outside']+=1;continue
        R['inside']+=1;t=b[0];left=None
        while t<=land:
            a2=at(P[b[3]],K[b[3]],t);q2=at(P[h],K[h],t)
            if a2 and q2 and math.dist(a2[:2],q2[:2])>13.5: left=land-t;break
            t+=.1
        cs=[(round(c[0]-land,1),str(S['names'].get(c[2],c[2]))) for c in S['casts'] if c[1]==h and b[0]-.2<=c[0]<=land+.3 and c[2]>1]
        for x,n in cs:
            (sp if land-x-land+0>=0 else sp).update([n])
        hit+=bool(H);cl.append(left)
        out.append((p[9:-4],S['members'][h][1],round(b[0]),'cast',round(land-b[0],1),'yd',round(d,1),'out s before',left and round(left,1),'hit',[round(x) for x in H],cs))
print(dict(R),'hit',hit,'out s before landing: median',round(st.median([x for x in cl if x]),1) if any(cl) else '','never out',sum(x is None for x in cl));print(sp.most_common(30))
for o in out: print(' ',*o)
