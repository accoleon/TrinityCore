import sys,collections as C,statistics as st
sys.path.insert(0,'/tmp/qw/x/r'); import mj,keys
W=C.Counter()
for P in mj.load('/tmp/qw/qr/p'):
    o=keys.build(P); mem=P['mem']; ev=P['ev']
    for x in [x for x in P['enc'] if x[0]=='The Hoardmonger']:
        a,b=x[1],x[2] or a+400
        thr=[e for e in ev if a<=e[0]<=b and e[2]=='damage' and e[3]=='taken' and e[4].get('spell')==1234734]
        waves=[]
        for e in thr:
            if not waves or e[0]-waves[-1][0]>1: waves.append([e[0],[]])
            d=e[4]; waves[-1][1].append((mem[e[1]][:4],round(100*(d.get('health_removed',0)+d.get('absorbed',0))/d['max_hp']),round(100*d['hp']/d['max_hp']),d.get('killed')))
        amz=[(e[0],e[3],e[4]) for e in ev if a-60<=e[0]<=b and (e[4].get('spell') in (51052,145629)) and e[2] not in('damage',)]
        print('==',P['s'],P['lv'],round(a),round(b),x[3])
        for t,h in waves: print(f"  wave {t-a:6.1f} abs {t:.1f}",h)
        for t,y,d in amz: 
            print(f"   amz {t-a:6.1f} {y}",{k:v for k,v in d.items() if k in('spell','what','state','reason','why','caster','eta_ms','what_for','target','kind','result','remaining_ms')})
