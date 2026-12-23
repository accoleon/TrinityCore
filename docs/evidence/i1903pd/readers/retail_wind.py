import json,pickle,math,statistics as st,collections as C
exec(open('/tmp/shel.py').read().split("tot=C.Counter")[0])
K={'22980036':639.34,'26019547':645.65,'26582959':651.18,'26968381':650.1,'26976463':693.48,'27177711':632.06,'27217303':671,'27263458':641,'27596246':741,'27681167':616.25,'27700909':646.59}
WL=11.2
tot=C.Counter();rat=[]
for r,p in K.items():
    o=json.load(open(W+r+'.json')); L=[u for u in o['units'] if not u['summon']]; sq=next(u for u in L if u['entry']==250478)
    n=len(o['members']); lines=[]
    dmg=[(d[0],d[5]) for d in o['done']]
    rate=lambda a,b: sum(x for t,x in dmg if a<=t<b)/(b-a)/1e6
    k=0
    while p+50*k<sq['death']:
        a=p+50*k; b=min(a+WL,sq['death']); k+=1
        s=C.Counter()
        for x,y,w,i in D[r]['iv']: s[i]+=max(0,min(b,y)-max(a,x))
        liv=[u for u in L if u['first']<=a and (u['death'] or 0)>a]
        T=n*(b-a); sh,ex,ri=s[1233904]/n,s[1252825]/n,s[1309964]/n
        ht=sum(x[4]+x[5] for x in o['taken'] if x[2]==1252825 and a<=x[0]<=b+1)
        hits=sum(1 for x in o['taken'] if x[2]==1252825 and a<=x[0]<=b+1)
        dr,cr=rate(a,b),(rate(a-10,a)+rate(b,b+10))/2
        lines.append(f"{a:.0f} (squall{a-sq['first']:+.0f}): shelter {sh:.1f} ring {ri:.1f} wind {ex:.1f} | hits {hits} {ht/1e6:.1f}M | living {len(liv)} | dps {dr:.1f}M, 10 s before/after {rate(a-10,a):.1f}/{rate(b,b+10):.1f}M")
        if len(liv)>=4: rat.append((dr,cr)); 
        tot['ex']+=s[1252825]; tot['n']+=1
    # departure from shelter 4/5: last time tank sheltered before the squall
    tank=next(s for s,v in o['members'].items() if v=='tank')
    dep=max((y for x,y,w,i in D[r]['iv'] if i==1233904 and w==tank and y<sq['first']-5 and y-x>10),default=0)
    allout=[max((y for x,y,w,i in D[r]['iv'] if i==1233904 and w==m and y<sq['first']+5),default=0) for m in o['members']]
    ph=(dep-p)%50
    print(f"== {r} +{o['level']} squall {sq['first']:.0f}-{sq['death']:.0f}; tank leaves the shelter {dep:.0f} = {ph:.0f} s after a wind began ({50-ph:.0f} before the next); squall hit {sq['first']-dep:.0f} s later")
    print('   '+'\n   '.join(lines))
print(tot, 'dps in wind / around', st.mean(a for a,b in rat), st.mean(b for a,b in rat), len(rat))
