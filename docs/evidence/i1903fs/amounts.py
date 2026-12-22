import pickle,collections,statistics as st
exec(open('/tmp/fs/spells.py').read().split("rows=coll")[0])
B=(0,.3,.5,.7,.85,.95,.999,9)
d=collections.defaultdict(list); tick=collections.defaultdict(list); tgt=collections.defaultdict(collections.Counter)
for o in O:
    if o['set']=='ref' and o['label']!='+24': continue
    if o['set']!='ref' and o['set'] not in('dn','dj'): continue
    k=key(o)
    for s,tg,sp,e,ov,cr,per,hb,mx in o['heals']:
        if hb is None: continue
        if not cr: d[sp,k,next(i for i in range(7) if hb<B[i+1]),per if sp==61295 else 0].append(e+ov)
print('median non-critical heal, k, by the health before it; ref/ours, n; ours = dn and dj')
for sp in(1064,77472,61295,73685,52042,1267745,73921,379,382311,382024,458357,462425,462384,1268684,31616,1263002,1287665):
  for per in((0,1) if sp==61295 else (0,)):
    print(f'{nm(sp)[:20]:20s}{sp:8d}{"t" if per else " "}',' | '.join('/'.join(f'{st.median(d[sp,k,i,per])/1e3:6.1f}({len(d[sp,k,i,per])})' if len(d[sp,k,i,per])>2 else '   -' for k in('ref +24','ours')) for i in range(7)))
