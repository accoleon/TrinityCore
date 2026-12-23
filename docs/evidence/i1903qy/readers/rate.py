import sys,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
P=[p for p in mj.load('/tmp/qw/qr/p',['bb'])][0]; ev,mem=P['ev'],P['mem']
print(C.Counter((e[2],e[3]) for e in ev if 1836<=e[0]<1862 and e[1]).most_common(40))
for a,b in((1836,1848),(1849,1861)):
    print(a,b)
    for m in ('Arms','Subt','Elem'):
        c=C.Counter();d=C.Counter()
        for e in ev:
            if not e[1] or not mem[e[1]].startswith(m) or not a<=e[0]<b: continue
            if e[2]=='damage' and e[3]=='done': d[(e[4].get('target_entry'),e[4].get('name') or e[4].get('spell'))]+=round(e[4]['amount']/1e6,2)
            elif e[2] in('cast','rotation','spell','ability'): c[(e[3],e[4].get('name') or e[4].get('spell'),e[4].get('result') or e[4].get('reason'))]+=1
        print(' ',m,'DMG',[(k[1],round(v,2)) for k,v in d.most_common(9)]); print('     CAST',c.most_common(16))
