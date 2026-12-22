"""The secondary stat pair of each converted piece that makes the staged gear's sheet equal the logged one. A converted piece keeps
its item level and stat total and takes the two secondary stats of the item it was made from, which the log does not carry.
residual = logged sheet - logged gear, enchants and gems - flask - weapon oils - potion drunk before the key start.
Usage: converted_stats.py"""
import itertools, numpy as np
N=['crit','haste','mastery','versatility']; ID={'crit':32,'haste':36,'mastery':49,'versatility':40}
# residual (crit, haste, mastery, versatility); pieces: item id, first and second secondary stat of the client's item with its rating
P={'Viadok':((101,-369,-117,385),[(271519,'mastery',142,'crit',58),(271517,'haste',103,'mastery',47),(271522,'mastery',139,'haste',62),(271516,'haste',98,'crit',53),(271518,'crit',130,'versatility',71),(271520,'haste',106,'versatility',45)]),
'Tuflashor':((-94,62,198,-164),[(271528,'haste',142,'versatility',59),(271526,'crit',104,'mastery',47),(271531,'crit',131,'haste',70),(271527,'haste',134,'crit',67),(271529,'versatility',106,'mastery',44)]),
'Kukokarn':((27,-130,221,34),[(271483,'haste',140,'crit',61),(271481,'mastery',103,'crit',54),(271486,'crit',146,'haste',63),(271482,'versatility',136,'haste',73),(271484,'mastery',105,'crit',46),(271440,None,106,None,45)]),
'Tretrarreis':((62,194,-116,-144),[(271456,'crit',140,'haste',61),(271454,'mastery',105,'crit',46),(271459,'mastery',148,'crit',61),(271455,'versatility',141,'mastery',68),(271457,'crit',101,'haste',50)]),
'Saedragliax':((-98,150,-47,-11),[(271510,'mastery',139,'crit',70),(271513,'haste',132,'versatility',69),(271509,'haste',135,'crit',74),(271511,'crit',100,'mastery',51)])}
pairs=list(itertools.permutations(range(4),2))
for who,(res,pcs) in P.items():
    opts=[]
    for iid,a,x,b,y in pcs:
        d=np.zeros((12,4)); ch=np.ones(12)
        for i,(p,q) in enumerate(pairs):
            d[i,p]+=x; d[i,q]+=y
            if a: d[i,N.index(a)]-=x; d[i,N.index(b)]-=y; ch[i]=0 if (N[p],N[q])==(a,b) else 1
            else: ch[i]=0
        opts.append((d,ch))
    tot=np.zeros((1,4)); cost=np.zeros(1)
    for d,ch in opts: tot=(tot[:,None]+d[None]).reshape(-1,4); cost=(cost[:,None]+ch[None]).reshape(-1)
    err=np.abs(tot-np.array(res)).max(1); best=err.min()
    ok=np.where(err<=max(best,12))[0]; i=ok[np.lexsort((err[ok],cost[ok]))[0]]
    e=(tot[i]-np.array(res)).round().astype(int); idx=[]
    j=i
    for _ in opts: idx.append(j%12); j//=12
    idx=idx[::-1]
    print(who,'pieces changed',int(cost[i]),'left over',dict(zip(N,e.tolist())),'best max error',round(best,1),'solutions within 12:',len(ok))
    for (iid,a,x,b,y),k in zip(pcs,idx):
        p,q=pairs[k]
        if (N[p],N[q])!=(a,b): print(f'   {iid} {a}/{b} -> crafted_stats={ID[N[p]]}/{ID[N[q]]} ({N[p]} {x}, {N[q]} {y})')
