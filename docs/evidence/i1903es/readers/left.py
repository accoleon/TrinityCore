"""The death table: every death by cause and class; left with the merged hit sizes, with the taunt, no stand row, and the potion."""
import replay
from net import *
DD=pickle.load(open('hd.pkl','rb')); K={(d['set'],d['run'],d['suf']):d for d in DD}; X=load()
for d in DD: d['L']=[a for a,q in d['as_']]; d['gated']=shifts(d,False)
T=collections.defaultdict(lambda:collections.Counter()); rows=[]
for x in X:
    d=K[(x['s'],x['P']['run'],x['P']['suf'])]; o=order(x); g=group(x); c='first' if o=='first' else 'back' if o.startswith('back') else 'later'
    replay.newsize=base; a=play(x,d['L'],d['L']); replay.newsize=withfix(x)
    b=play(x,d['gated'],d['L']); e=play(x,d['gated'],d['L'],(.25,.5,0))
    for k,v in (('n',1),('sizes',a),('rows',b),('potion',e)): T[g][(k,c)]+=v; T['total'][(k,c)]+=v
    rows.append((x['n'],x['s'],x['P']['run'],x['P']['suf'],c,g,a,b,e))
print('| cause | deaths (first/back/later) | left, merged hit sizes | + taunt at once, no stand row | + healing potion |'); print('|---|---|---|---|---|')
for g,t in sorted(T.items(),key=lambda e:(e[0]=='total',-sum(e[1][('n',c)] for c in ('first','back','later')))):
    f=lambda k:f"{sum(t[(k,c)] for c in ('first','back','later'))} ("+'/'.join(str(t[(k,c)]) for c in ('first','back','later'))+')'
    print('|',g,'|',' | '.join(f(k) for k in ('n','sizes','rows','potion')),'|')
print(); print('n\tset\trun\tparty\tclass\tcause\tleft_sizes\tleft_rows\tleft_potion')
for r in rows: print('\t'.join(str(int(v)) if isinstance(v,bool) else str(v) for v in r))
