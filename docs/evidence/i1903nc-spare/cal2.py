import json,math,collections
R=json.load(open('/tmp/nc/rows.json')); S=[];last={}
# a gather decided again with no fight in between is one gather: the last decision counts
by=collections.OrderedDict()
for r in R:
    k=(tuple(r['key'])); q=by.setdefault(k,[])
    if q and q[-1]['pulls']==r['pulls'] and q[-1]['fight'] is None and not q[-1]['died']: q[-1]=r
    else: q.append(r)
S=[r for v in by.values() for r in v]; json.dump(S,open('/tmp/nc/gathers.json','w'))
print(len(R),'->',len(S),'ma',sum(r['ma'] for r in S))
def tab(rows,f,bands,label):
    print(label)
    for a,b in zip(bands,bands[1:]):
        x=[r for r in rows if a<=f(r)<b]
        if x:
            e=sum(r['c'] for r in x); o=sum(r['died']>0 for r in x); print(f'  {a}-{b} n {len(x)} expected {e:.1f} seen {o} deaths {sum(r["died"] for r in x)}  wipes(4+) {sum(r["died"]>3 for r in x)}')
for nm,x in (('ma',[r for r in S if r['ma']]),('lq3-7',[r for r in S if not r['ma']])):
    tab(x,lambda r:r['c'],[0,.1,.2,.3,.4,1.1],nm)
    tab([r for r in x if not r['beside']],lambda r:r['n'],[0,10,14,18,40],nm+' fresh by size')
    tab([r for r in x if r['beside']],lambda r:r['beside'],[1,4,7,10,40],nm+' beside k')
    tab([r for r in x if r['beside']],lambda r:r['beside']+r['n'],[1,9,12,15,18,40],nm+' beside total')
for r in S:
    if r['beside']>=9 or r['died']>3: print(r['key'],r['route'],r['pulls'][:40],r['n'],'+',r['beside'],round(r['c'],2),'died',r['died'],r['first'] and round(r['first']),r['reason'],'t',round(r['t']))
