"""casts.py: casts a key per member on trash+boss, by what is alive, for long-cooldown abilities; ours beside the logs"""
import collections as C,pickle,sys
from gap import S,tot
names=S['26968381'].s['names']
def nm(x): return names.get(x) or str(x)
def main(ks):
    out=C.defaultdict(lambda:C.defaultdict(list))
    for k in ks:
        for q,v in S[k].s['c'].items():
            for t,x in v: out[q][x].append((k,t))
    return out
if __name__=='__main__':
    L=main(['26968381']); O=main([k for k in S if k[:3]=='rgb']); n=4
    print(type(names), len(names))
    for q in('Arms','Elemental','Subtlety','Blood','Holy'):
        print('##',q)
        xs=set(L[q])|set(O[q])
        for x in sorted(xs,key=lambda x:-max(len(L[q][x]),len(O[q][x])/n)):
            a=len(L[q][x]); b=len(O[q][x])/n
            if max(a,b)>=1: print('   %8d %-30s log %4d  rgb %5.1f'%(x,nm(x)[:30] if isinstance(nm(x),str) else nm(x),a,b))
