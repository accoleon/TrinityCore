from lib import *
for rid in ('26968381','22980036'):
    r,end=ref(rid); pl=r.players(); t=next(i for i,p in pl.items() if p['spec']=='DeathKnight-Blood')
    L=[(e['type'],e.get('stack')) for e in r.events('Buffs') if e.get('targetID')==t and e['abilityGameID']==273947]
    print(rid,C.Counter(L))
    bb=C.Counter(); H=C.defaultdict(int)
    for e in r.events('DamageDone'):
        if e['type']=='damage' and e.get('sourceID')==t and e['abilityGameID']==50842: H[e['timestamp']]+=1
    E=sorted((e['timestamp'],e['type'],e.get('stack')) for e in r.events('Buffs') if e.get('targetID')==t and e['abilityGameID']==273947)
    ch=C.defaultdict(C.Counter); cur=0; ei=0; gr=[]
    for x in sorted(H):
        if gr and x-gr[-1][0]<150: gr[-1][1]+=H[x]
        else: gr.append([x,H[x]])
    def st(x):
        c=0
        for a,ty,s in E:
            if a>x: break
            c={'applybuff':1,'applybuffstack':s or c,'removebuff':0,'removebuffstack':s or c}.get(ty,c)
        return c
    for x,n in gr: ch[min(n,8)][(st(x-20),st(x+250))]+=1
    for n in sorted(ch): print('  enemies',n,ch[n].most_common(8))
