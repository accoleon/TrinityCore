"""reposition.py RETAIL.json: every Reposition 1266207 of a Bonded Beasttamer and the first Shoot 1246847 after it: seconds, begun or instant, target (tank or not), its hit; at fewer hits than casts the log's 'hits' part is missing"""
import json,sys,collections as C
R=json.load(open(sys.argv[1])); G=C.Counter(); ex=[]; tot=0; inst=C.Counter()
for x in R['units']:
    if x['entry']!=245145: continue
    r=R['runs'][x['run']]; cs=x['casts']
    b=[c[0] for c in cs if c[1]==1246847 and c[2]=='begin']; d=[(c[0],c[3]) for c in cs if c[1]==1246847 and c[2]=='cast']
    for t,tg in d:
        if not any(1.2<t-q<2.6 for q in b): inst['tank' if tg==r['tank'] else 'other' if tg else 'none']+=1
    for c in cs:
        if c[1]!=1266207 or c[2]!='cast': continue
        tot+=1; n=[(round(t-c[0],2),'tank' if tg==r['tank'] else 'other',any(1.2<t-q<2.6 for q in b)) for t,tg in d if 0<=t-c[0]<4][:1]
        h=[(round(q[0]-c[0],1),'tank' if q[3]==r['tank'] else 'other') for q in x['hits'] if q[1]==1246847 and 0<=q[0]-c[0]<3][:2]
        G[(n[0][1],'timed' if n[0][2] else 'instant') if n else 'no Shoot within 4 s']+=1; ex.append((r['level'],c[3]==r['tank'],n,h))
print('Repositions',tot,'first Shoot after',G.most_common()); print('Shoots with no begin, by target',inst); print(ex[:14])
