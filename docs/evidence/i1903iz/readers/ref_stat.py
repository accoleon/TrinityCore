"""ref_stat.py THROWS.txt: from ref_throws.py: throws a wave, hits on one member a Supplies, repeats from wave to wave against three of five at random, the gap between hits on one member, by distance."""
import re,sys,collections as C,statistics as st
from math import comb
def parse(f):
    refs=[];cur=None
    for l in open(f):
        if l.startswith('##'): cur=dict(n=l.split()[1],mem=re.findall(r"'(\w+)': [\d.]+",l),S=[]);refs.append(cur);continue
        if l.startswith('raw'): continue
        if not l.strip(): cur['S'].append([]);continue
        m=re.match(r"\s*([\d.]+) \+([\d.]+) (\S+)\s+thrown\+\s*(-?[\d.]+) d\s+([\d.]+) amt ([\d.]+) abs ([\d.]+) mit ([\d.]+) unm ([\d.]+) raw (\d+) ht (\d+) hp (\S+) \[\((\d+)",l)
        if m: cur['S'][-1].append(dict(t=float(m[1]),dt=float(m[2]),who=m[3],th=float(m[4]),d=float(m[5]),amt=float(m[6]),ab=float(m[7]),mit=float(m[8]),unm=float(m[9]),raw=int(m[10]),near=int(m[13])))
        elif cur: print('unparsed',l[:80])
    return refs
if __name__=='__main__':
    refs=parse(sys.argv[1]); allS=[]
    for r in refs:
        W=C.Counter();H=C.Counter();same=0;ov=[];rank=C.Counter()
        for s in r['S']:
            w=[[],[],[]]
            for h in s: w[min(2,max(0,round(h['th']/2.2)))].append(h['who'])
            for i,x in enumerate(w): W[i+1,len(x)]+=1; same+=len(x)-len(set(x))
            if w[2]:
                for m in r['mem']: H[sum(m in set(x) for x in w)]+=1
            for a,b in zip(w,w[1:]):
                if len(a)==3==len(b): ov.append(len(set(a)&set(b)))
            allS.append((r['n'],w))
        print(r['n'],r['mem'],'\n  waves (index,hits):n',dict(sorted(W.items())),'two of one wave on one member',same,'\n  hits a member a Supplies',dict(sorted(H.items())),'overlap of full neighbouring waves',C.Counter(ov), 'by member',C.Counter(h['who'] for s in r['S'] for h in s))
    print('binomial expectation of 0..3 with p .6:',[round(comb(3,k)*.6**k*.4**(3-k),3) for k in range(4)],'overlap 1,2,3 at random:',[.3,.6,.1])
