"""rows.py: per archive the raw damage a creature-second on the members beside the tank at +24, by entry."""
import sys
import replay as R, collections as C, statistics as st
def tab(e):
    G=C.defaultdict(list)
    for f in R.F:
        if not R.clean(f): continue
        k=R.mult(f['level'])/R.mult(24); end=min([d[0] for d in f['deaths']]+[len(f['t_raw'])])
        if end<len(f['t_raw']): continue
        s=sum(max(0,min(end,l[1])-max(0,l[0])) for l in f['life'].values() if l[2]==e)*k
        if s>8: G[(f['src'] if f['src']!='ref' else f['run'][:6]),f['spec'][:5],f['level']].append((s,f['o_hits'][e]))
    print(e,R.SEED[e]); 
    for g,v in sorted(G.items()): print('  ',g,len(v),round(sum(x[0] for x in v)),'mean',round(sum(x[1] for x in v)/sum(x[0] for x in v)/1e3),'per fight',sorted(round(x[1]/x[0]/1e3) for x in v)[::max(1,len(v)//8)])
for e in (241816,250478,245855,241876,241869,241911,241813): tab(e)
