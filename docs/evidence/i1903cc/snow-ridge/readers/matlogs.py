from common import *
# the first 60 s of the snow: enemies hit, Matriarchs and Yearlings alive together at 10/20/30/45 s, party damage in the first 45 s, from damage done
def read(tag,D,s0):
    F={}
    for t,k,e,a in D:
        if k not in F: F[k]=[t,t,e,0]
        F[k][1]=t; F[k][3]+=a
    al=lambda e,x:sum(1 for a,b,q,_ in F.values() if (q==e if e else q not in(246591,)) and a<=s0+x<b)
    dmg=sum(a for t,k,e,a in D if s0<=t<=s0+45)/1e6
    return tag,[al(241808,x) for x in(5,10,20,30,45)],[al(241809,x) for x in(5,10,20,30,45)],[al(0,x) for x in(5,10,20,30,45)],round(dmg)
print('Matriarchs, Yearlings, all enemies alive at +5/10/20/30/45 s of the snow; party damage in those 45 s (M)')
for r in REFS:
    R=ref(r); lo,sn,hi,dd=refwin(R); A,_=R.master(); ent=lambda i:A.get(i,{}).get('gameID')
    D=[(R.fs(e['timestamp']),(e['targetID'],e.get('targetInstance',0)),ent(e['targetID']),e.get('amount',0)+e.get('absorbed',0)) for e in dd if ent(e.get('targetID')) and sn-15<=R.fs(e['timestamp'])<=sn+150]
    print(*read(r,D,sn))
for n,rn in [('lq11',4),('lq12',4)]+[(LIVE,int(a)) for a in sys.argv[1:]]:
    for k in keys(n,rn):
        if not k.snow: continue
        D=[((t-k.start)/1000,u,k.unit(u)[0],(a or 0)+(b or 0)) for t,u,a,b in k.q("select t,target,amount,absorbed from damage_done where run_id=? and instance_id=? and t between ? and ? order by t",rn,k.inst,k.snow-15000,k.snow+150000)]
        print(n[-6:],rn,*read(k.suf,D,k.s(k.snow)))
