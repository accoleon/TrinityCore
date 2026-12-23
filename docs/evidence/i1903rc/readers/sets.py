# The two sets side by side: how often the healer was marked, how often with nothing up, and how it ended; the chance of the difference by the draw alone (Fisher, one side).
import csv
from math import comb
R=list(csv.DictReader(open('/tmp/rc/waves.tsv'),delimiter='\t')); H=[r for r in R if r['member']=='Holy']; n={}
big=lambda r:any(a in r['own_or_external_auras'] for a in('Divine Protection','Divine Shield','Aura Mastery','Rallying')) or '1307578' in r['absorbs']
for s in('qz','qr'):
    waves={(r['pull'],round(int(r['wave_s'])/4)) for r in R if r['set']==s}
    h=[r for r in H if r['set']==s]; b=[r for r in h if not big(r)]; dead=lambda q:sum(r['died']=='1' for r in q); n[s]=(dead(h),len(h),dead(b),len(b))
    print(s,'waves with a hit',len(waves),'healer hit',len(h),'died',dead(h),'| with no Divine Protection, Rallying Cry or trinket',len(b),'died',dead(b))
    for r in b:
        if r['died']=='0': print('   lived',r['pull'],r['wave_s'],int(r['original'])//1000,r['absorbs'],r['own_or_external_auras'])
for i,l in((0,'all hits'),(2,'uncovered hits')):
    a,b=n['qz'][i:i+2]; c,d=n['qr'][i:i+2]
    print(l,f'{a}/{b} against {c}/{d}: chance by draw alone',round(sum(comb(b,k)*comb(d,a+c-k)/comb(b+d,a+c) for k in range(a,min(b,a+c)+1) if a+c-k<=d),2))
