"""eff.py: +24 parties of both runs up to route pull 12 dead: damage done to creatures, kills, seconds by creatures struck, damage at equal count"""
from lib import *
P12={}
for r in('r4','r5'):
    for l in open('rounds-%s.txt'%r):
        x=l.split(' | ')
        if len(x)>8 and x[1].startswith('+'):P12[r,x[0]]=float(x[4])
import sys
sf=sys.argv[1].split()
B=C.defaultdict(list); Pr={}
for r,R in(('r4',3),('r5',2)):
    for p in parties('../%s.sqlite'%r,R,sf):
        e=P12[r,p['s']]; D=C.Counter();S=C.defaultdict(set);tot=0;kill=C.Counter();by=C.Counter();ent=C.Counter()
        for t,g,k,pl,x,y in p['ev']:
            if t>e+.5:break
            if k=='damage.done' and '"target_entry":0,' not in pl:
                d=J(pl);
                if d['target'].startswith('Viadok') : continue
                a=d['amount'];D[int(t/3)]+=a;S[int(t/3)].add(d['target_guid']);tot+=a;by[p['M'][g]]+=a;ent[d['target']]+=a
                if d['killed']:kill[d['target']]+=1
        cnt=C.Counter()
        for i in D:B[r,len(S[i])].append(D[i]/3);cnt[min(len(S[i]),12)]+=3
        Pr[r,p['s']]=(e,tot,D,S,by)
        print(r,p['s'],'p12 %.0f dmg %.0fM act %d s  M/s %.2f'%(e,tot/1e6,3*len(D),tot/1e6/3/len(D)),'kills',dict(kill),'n:',' '.join('%d:%d'%x for x in sorted(cnt.items())),'by',{k:round(v/1e6) for k,v in by.items()},'ent',{k:round(v/1e6) for k,v in ent.items()})
print('n  r4 mean M/s (bins) r5')
m={}
for n in range(1,16):
    a,b=B['r4',n],B['r5',n]
    if a and b:print(n,'%.2f (%d)  %.2f (%d)'%(st.mean(a)/1e6,len(a),st.mean(b)/1e6,len(b)))
    ab=a+b
    if ab:m[n]=st.mean(ab)
for k,(e,tot,D,S,by) in Pr.items():
    pred=sum(3*m.get(len(S[i]),m[max(m)]) for i in D)
    print(k,'observed/predicted at equal struck count %.2f, mean struck %.1f'%(tot/pred,st.mean(len(S[i]) for i in D)))
