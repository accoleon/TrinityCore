import sys,statistics as st; sys.path.insert(0,'.'); import lib,ev,math,bisect
S=lib.load('rg.pkl'); ev.S={k:v.s for k,v in S.items()}
def near(x,sp,t):
    p=x.s['pos'][sp]; q=x.s['pos']['Blood']; f=lambda v:v[min(len(v)-1,bisect.bisect_left(v,(t,)))]
    a,b=f(p),f(q); return math.dist(a[1:3],b[1:3])
for g in ('rga','rgb'):
    R={}
    for k in sorted(S):
        if k[:3]!=g: continue
        x=S[k]; stand=sorted(t for t,s,n,*r in ev.rows(k,"type in('stand') and feature='pull'",-5,2500) if s=='Blood')
        for a,b in lib.spans([i for i in x.trash if len(x.alive[i])>=8],6):
            if b-a<12: continue
            z=[t for t in stand if a-15<=t<=b]
            if not z: continue
            o=[round(z[0]-a)]
            for sp,m in (('Subtlety',121471),('Arms',107574),('Arms',167105)):
                u=[t for t,s in x.s['c'][sp] if s==m and a-6<=t<=b]
                j=next((i for i in range(int(z[0])-3,int(b)) if len(set().union(*[x.hit[sp][q] for q in range(i,i+3)]))*2>=len(x.alive[i])>0),None)
                prev=max([t for t,s in x.s['c'][sp] if s==m and t<a-6],default=-999)
                o.append((None if j is None else round(j-z[0]), round(u[0]-z[0]) if u else None, round(max(0,prev+ (90 if m!=167105 else 45)-z[0]))))
            print(k,int(a),'stand+',o[0],'| join, cast after stand, cd left at stand: SB',o[1],'Av',o[2],'CS',o[3])
