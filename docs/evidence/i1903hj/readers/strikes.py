"""strikes.py PKL SPEC [SIDE,...] : per ability the four factors, 0-40 s from the stand, reference / ours pooled:
strikes a minute (hits within 60 ms are one strike), creatures a strike, damage a hit with its critical part taken out (amount / 2 on a critical), critical share.
cap column: the damage a hit x sqrt(max(1, n/cap)) with the cap that the sides' own spread fits best is left to the reader; f1 = the median damage of a non-critical hit in strikes of 5 and fewer, 6-9, 10-13, 14+"""
import sys,pickle,collections as Co,statistics as st
S=pickle.load(open(sys.argv[1],'rb')); spec=sys.argv[2]; N=dict(S['ref']['names']); N[0]='Melee'
sides=sys.argv[3].split(',') if len(sys.argv)>3 else [x for x in S if x!='ref']
def strikes(s):
    g=[k for k,v in s['who'].items() if v==spec][0]; o=Co.defaultdict(list)
    for t,p,sp,tg,a,k,c in sorted(s['D'],key=lambda r:r[0]):
        if p!=g or not 0<=t<=40: continue
        L=o[sp]
        if L and t-L[-1][0]<.06 and tg not in L[-1][1]: L[-1][1].add(tg); L[-1][2].append((a,c))
        else: L.append([t,{tg},[(a,c)]])
    return o
def agg(os):
    r={}
    for sp in {k for o in os for k in o}:
        L=[x for o in os for x in o.get(sp,())]; H=[h for x in L for h in x[2]]; n=len(os)
        b={}
        for lab,lo,hi in(('1-5',1,5),('6-9',6,9),('10-13',10,13),('14+',14,99)):
            v=[a for x in L if lo<=len(x[1])<=hi for a,c in x[2] if not c]; b[lab]=(st.median(v),len(v)) if len(v)>4 else None
        r[sp]=dict(dps=sum(a for a,c in H)/40/n,spm=len(L)*1.5/n,n=len(H)/len(L),base=sum(a/(2 if c else 1) for a,c in H)/len(H),crit=sum(c for a,c in H)/len(H),b=b)
    return r
A=agg([strikes(S['ref'])]);B=agg([strikes(S[x]) for x in sides])
print('%-26s | dps k ref ours | strikes/min | creatures | base hit k | crit | non-crit hit by creatures, ref // ours'%spec)
for sp in sorted(set(A)|set(B),key=lambda x:-(A.get(x,{'dps':0})['dps']-B.get(x,{'dps':0})['dps'])):
    a,b=A.get(sp),B.get(sp); z=dict(dps=0,spm=0,n=0,base=0,crit=0,b={}); a=a or z;b=b or z
    if max(a['dps'],b['dps'])<5000: continue
    f=lambda q:' '.join('%s'%('%.0f'%(q['b'][k][0]/1000) if q['b'].get(k) and q['b'][k][0]>1e4 else '%.1f'%(q['b'][k][0]/1000) if q['b'].get(k) else '-') for k in('1-5','6-9','10-13','14+'))
    print('%7d %-18s | %4.0f %4.0f | %5.1f %5.1f | %4.1f %4.1f | %5.1f %5.1f | %.2f %.2f | %s // %s'%(sp,(N.get(sp) or '?')[:18],a['dps']/1e3,b['dps']/1e3,a['spm'],b['spm'],a['n'],b['n'],a['base']/1e3,b['base']/1e3,a['crit'],b['crit'],f(a),f(b)))
print('sum',round(sum(x['dps'] for x in A.values())/1e3),round(sum(x['dps'] for x in B.values())/1e3))
