"""effective healing (with overhealing) of the healer in windows of 10 s by the health the party lost a second, 7 and more creatures, healer alive"""
import pickle,collections
O=pickle.load(open('/tmp/fs/both.pkl','rb')); D=collections.defaultdict(list)
for o in O:
    if o['set']=='ref' and o['label']!='+24': continue
    k='ref +24' if o['set']=='ref' else 'ours'; n=o['n']; hd=min([t for t,m in o['dead'] if m==o['h']] or [1e9]); e=[0]*(n+2); r=[0]*(n+2)
    for h in o['heals']:
        if 0<=h[0]<=n: e[int(h[0])]+=h[3]; r[int(h[0])]+=h[3]+h[4]
    for s in range(0,n-9,5):
        a=o['alive'][s:s+10]; A=sum(a)/len(a)
        if A<6.5 or s+10>hd: continue
        L=sum(map(sum,o['loss'][s:s+10]))/10; b=next((x for x in(200,300,400,500,600) if abs(L/1e3-x)<50),None)
        if b is None: continue
        for g in('7-10' if A<10.5 else '11-16' if A<16.5 else '17+','all'): D[k,b,g].append((sum(e[s:s+10])/1e4,sum(r[s:s+10])/1e4))
for b in(200,300,400,500,600):
    print(b,'k:',' | '.join(f"{g}: "+' / '.join((f"{sum(x[0] for x in v)/len(v):.0f} ({sum(x[1] for x in v)/len(v):.0f}) n{len(v)}" if (v:=D[k,b,g]) else '-') for k in('ref +24','ours')) for g in('7-10','11-16','17+','all')))
