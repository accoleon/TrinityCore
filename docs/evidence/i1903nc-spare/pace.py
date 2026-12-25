import json,statistics as st,bisect
logs=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ma/report/report.json'))['logs']
def left(log,f,b):
    r=log['reach']; t=next((t for t,n in r['forces'] if n>=f),r['time']) if f else 0
    return r['time']-max(t,r['bosses'][b-1] if b else 0)
K=json.load(open('/tmp/nc/keys.json')); print('own seconds left / log 26968381 (blood) seconds left, by place')
rat={}
for k in K:
    if k['route']!='blood' or not k['result']: continue
    bl=logs['26968381']
    row=[]
    for name,f in [('0',0),('150',150),('boss1',None),('350',350),('500',500),('boss2',None),('700',700)]:
        if name.startswith('boss'):
            t=k['kills'][int(name[4])-1][1]
        else: t=next((t for t,n in k['forces'] if n>=f),0) if f else 0
        ff=max([n for t2,n in k['forces'] if t2<=t] or [0]); b=sum(e<=t+.5 for a,e,x in k['kills'])
        L=left(bl,ff,b); mine=k['end']-t; row.append(round(mine/L,2)); rat.setdefault(name,[]).append(mine/L)
    print(k['set'],k['inst'],round(k['end']),len(k['died']),row)
print({n:(round(st.median(v),2),round(sorted(v)[int(len(v)*.8)],2)) for n,v in rat.items()})
print('other routes: seconds from place A to B, ours over the log of the route')
for k in K:
    if k['set']!='i1903ma': continue
    r='26968381' if k['route']=='blood' else k['route'][4:]; L=logs[r]['reach']; b=[0]+[e for a,e,x in k['kills']]; lb=[0]+L['bosses']
    print(k['inst'],k['route'],len(k['died']),[(round(b[i+1]-b[i]),round(lb[i+1]-lb[i]),round((b[i+1]-b[i])/(lb[i+1]-lb[i]),2)) for i in range(len(b)-1)])
