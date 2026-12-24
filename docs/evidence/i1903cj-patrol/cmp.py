# per-key values of keys.py, before (lq15, lq17) against after; usage: cmp.py <dir with <set>/ev.sqlite> [before sets]
import sys,random; sys.path.insert(0,sys.argv[1])
from math import comb
from statistics import mean,median
import keys
B=[r for s in (sys.argv[2:] or ('lq15','lq17')) for r in keys.main('%s/%s/ev.sqlite'%(sys.argv[1],s))]
sets={'w1':['w1'],'w2':['w2'],'w3':['w3'],'w2+w3':['w2','w3']}
def fisher(a,n,b,m):
    k=a+b; N=n+m; p=lambda x: comb(n,x)*comb(m,k-x)/comb(N,k) if 0<=k-x<=m else 0
    p0=p(a); return sum(p(x) for x in range(0,min(k,n)+1) if p(x)<=p0*1.0000001)
def perm(x,y,n=20000):
    d=abs(mean(x)-mean(y)); a=x+y; R=random.Random(1); h=0
    for _ in range(n):
        R.shuffle(a); h+=abs(mean(a[:len(x)])-mean(a[len(x):]))>=d-1e-9
    return (h+1)/(n+1)
def num(v): return float(v) if v is not None and not isinstance(v,str) else (float(v[1:]) if isinstance(v,str) and v.startswith('>') else None)
print('before %d keys: %s'%(len(B),' '.join(sys.argv[2:]) or 'lq15 lq17'))
for name,ss in sets.items():
    A=[]
    try: A=[r for s in ss for r in keys.main('%s/%s/ev.sqlite'%(sys.argv[1],s))]
    except Exception as e: print(name,'none',e); continue
    print('==',name,len(A))
    for lab,f in (('11000565 joins',lambda r:'j565' in r),('11000565 joins on the walk back',lambda r:'after:regroup' in r.get('j565','')),('11000593 joins',lambda r:'j593' in r),('a wipe',lambda r:r['wipes']>0),('Hoardmonger hit by 420 s',lambda r:r['hoard'] is not None)):
        a,b=sum(map(f,A)),sum(map(f,B)); print('%-34s before %d/%d after %d/%d p %.3f'%(lab,b,len(B),a,len(A),fisher(a,len(A),b,len(B))))
    for lab,f in (('waited s',lambda r:float(r['wait'].split()[0])),('pull 8 drawn, keys that drew it',lambda r:num(r['drawn8'])),('draw to stand s',lambda r:r['stand8']-r['drawn8'] if r['stand8'] and r['drawn8'] else None),('second gather end to boss s (420 cut)',lambda r:num(r['g3'])),('pack alive at boss',lambda r:num(r['alive8'])),('deaths',lambda r:float(r['deaths'].split()[0]))):
        x=[v for v in map(f,B) if v is not None]; y=[v for v in map(f,A) if v is not None]
        print('%-38s before n%d mean %.1f med %.1f | after n%d mean %.1f med %.1f | p %.3f'%(lab,len(x),mean(x),median(x),len(y),mean(y),median(y),perm(x,y)))
