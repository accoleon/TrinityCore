"""The first 48 s: the tank's place, creatures alive (new ones by entry), the tank's distance to the pack's centre, each member's distance to the centre, damage a second."""
import base,sec,json,sys,math,collections as C
def show(S,hi=48,step=3):
    o=S['from'];b=sec.series(S);R=sec.seconds(S);M=S['members'];seen=set()
    H=C.Counter()
    for r in S['dealt']: H[(r[1],int((r[0]-o)//step))]+=r[5]
    print('==',S['label'],round(o),{str(M[g][1])[:9]:g for g in M}.keys())
    for i in range(0,min(hi,len(R)),step):
        t=o+i+step/2;new=C.Counter(S['unit'].get(u,(0,'?'))[1] for u,(x,y) in b.items() if o+i-(1 if i==0 else 0)<=x<o+i+step);r=R[i+step//2]
        c=r.get('c');ps=[]
        for g in M:
            p=sec.at(S,g,t);ps.append(f"{str(M[g][1])[:4]}:{math.dist(p,c):.0f}/{H[(g,i//step)]/step/1e3:.0f}" if p and c else str(M[g][1])[:4]+':?')
        print(i,'n',r['n'],'T',tuple(round(x) for x in r['T']) if r.get('T') else None,'c',c and tuple(round(x) for x in c),'c10',round(r.get('c10',0),2),' '.join(ps),'NEW',dict(new) or '')
if __name__=='__main__':
    for a in sys.argv[1:]:
        if a.isdigit(): show(base.log(a))
        else:
            d,l=a.split('.');[show(S) for S in base.keys(d) if S['label']==l]
