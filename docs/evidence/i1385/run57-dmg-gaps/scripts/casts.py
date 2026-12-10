import json,statistics,sys
d=json.load(open(sys.argv[1]))
for hero,ps in d.items():
    print('hero',hero,'players',len(ps))
    keys=set(k for p in ps for k in p['abilities'])
    rows=[]
    for k in keys:
        v=[(p['abilities'][k]['casts']*60/p['seconds'], p['abilities'][k]['hits']*60/p['seconds'], p['abilities'][k]['share'], p['abilities'][k]['total']/max(1,p['abilities'][k]['hits']), p['abilities'][k]['total']/max(1,p['abilities'][k]['casts'])) for p in ps if k in p['abilities']]
        rows.append((sum(x[2] for x in v)/len(ps),k,statistics.median(x[0] for x in v),statistics.median(x[1] for x in v),statistics.median(x[3] for x in v),statistics.median(x[4] for x in v)))
    for s,k,c,h,mh,mc in sorted(rows,reverse=True)[:int(sys.argv[2]) if len(sys.argv)>2 else 14]: print(f'  {k:40s} share {100*s:5.1f} casts/min {c:5.1f} hits/min {h:6.1f} mean hit {mh:8.0f} per cast {mc:8.0f}')
