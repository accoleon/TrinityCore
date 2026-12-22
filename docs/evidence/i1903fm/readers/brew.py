"""The size of a tank's hits under Fortifying Brew 115203 (0.5 to 14.5 s after the cast) over the size without it, per source and spell, from extract.py's files."""
import pickle,collections,statistics as st,sys
from rule import CLS,DIR
M=collections.defaultdict(lambda:([],[]))
for s in sys.argv[1:] or ('dd','df','dg','dn','dj'):
    d=pickle.load(open(f'{DIR}/h_{s}.pkl','rb')); b=d['bots']; F=collections.defaultdict(list)
    for r,g,t,sp in d['C']:
        if sp==115203: F[(r,g)].append(t)
    for r,g,t,q in d['D']:
        if q['spell']==115203: F[(r,g)].append(t)
    for h in d['H']:
        r,t,g=h[:3]
        if CLS.get(b[g][1])=='tank': M[(h[4],h[5],h[7])][any(500<t-a<14500 for a in F[(r,g)])].append((h[8],h[14]))
part=lambda L:[x/o for x,o in L if o]
q=lambda c,a:round(st.median(part(c))/st.median(part(a)),3) if part(c) and part(a) else '-'
print('source, spell, kind, hits without, hits under it, median size under it / without, median (size / size before the tank) under it / without')
for k,(a,c) in sorted(M.items(),key=lambda x:-len(x[1][1]))[:12]:
    if a and c: print(*k,len(a),len(c),round(st.median(x for x,_ in c)/st.median(x for x,_ in a),3),q(c,a),sep='\t')
