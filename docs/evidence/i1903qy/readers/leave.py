import sys,math,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
for P in mj.load('/tmp/qw/qr/p',['aa','ab','ba','bb','bc']):
    ev=P['ev'];mem=P['mem'];D=[e for e in ev if e[2]=='damage' and e[3]=='done' and e[4].get('target_entry')==250478];a,b=D[0][0],min(D[-1][0],D[0][0]+60)
    o=[e[0] for e in ev if e[2]=='pull' and e[3]=='leftover' and e[4].get('result')=='overlap' and a<e[0]<b][0]
    print(P['s'],'first blow',round(a),'overlap',round(o),'end',round(b))
    for t in range(int(o)-2,int(b)+1,2):
        r={}
        for e in ev:
            if e[1] and t<=e[0]<t+2 and e[5] is not None: r[mem[e[1]][:4]]=round(math.dist((e[5],e[6]),(4519.3,-5300.5)))
        d=C.Counter()
        for e in D:
            if t<=e[0]<t+2: d[mem[e[1]][:4]]+=e[4]['amount']/1e6
        print('  ',t,r,{k:round(v,2) for k,v in d.items()})
