import json,re,sys,os,itertools,numpy as np
KIND=dict(TRAP='T',REMNANT='R',AMBUSH='A',RIPOSTE='P',WQ='W',ANGUISH='C',RARE='X',CHEST='Y')
FIX=json.load(open('/tmp/i1378j-w/fix.json')) if os.path.exists('/tmp/i1378j-w/fix.json') else {}
def seq(v):
    D=json.load(open(f'/tmp/i1378j-w/lab/{v}.json')); red=np.array(D['red']); fx=FIX.get(v,{})
    ev=[]
    for e in D['events']:
        if e[1]!='PROG': continue
        k=KIND.get(e[2],'?'); x=(e[5] if len(e)>5 else '').lower()
        if k=='?':
            if 'coalesc' in x: k='C'
            elif 'attempting' in x: k='T'
            elif 'world quest' in x or 'worldquest' in x: k='W'
        ev.append([e[0],k,'seen'])
    R=f'/tmp/i1378j-w/lab/{v}.runs'
    if os.path.exists(R):
        last=-99
        for k,a,b in sorted(json.load(open(R)),key=lambda r:r[1]):
            m=re.match(r'toast(\d+)$',k)
            if m and int(m[1])<=20 and not any(a-4<=t<=b+2 for t,_,_ in ev) and a-last>5: ev.append([a,'R','toast']); last=a
    for e in D['events']:      # an ambush whose "+Hunt Progress" the text recognition lost in the fight
        if e[1]=='AMB' and not any(k=='A' and e[0]<=t<=e[0]+45 for t,k,_ in ev) and ev[0][0]-20<e[0]<(next((x[0] for x in D['events'] if x[1]=='REVEAL'),0) or 0)-3:
            ev.append([e[0]+10,'A','inferred'])
    for t,k in fx.get('set',{}).items():
        for e in ev:
            if abs(e[0]-float(t))<.3: e[1]=k
    ev=[e for e in ev if not any(abs(e[0]-t)<.3 for t in fx.get('drop',[]))]+[[t,k,'eye'] for t,k in fx.get('add',[])]
    ev.sort(); rev=next((e[0] for e in D['events'] if e[1]=='REVEAL'),None)
    st=[]
    for i,e in enumerate(ev):
        a=int(e[0]*2)+2; b=int((ev[i+1][0] if i+1<len(ev) else e[0]+4)*2)-1
        z=red[a:max(a+1,b)]; q=np.percentile(z,70) if len(z) else -1
        st.append(0 if q<28 else 1 if q<76 else 2)
    st=[int(max(st[:i+1])) for i in range(len(st))]
    if rev: st[-1]=3
    for t,s in fx.get('state',{}).items():
        for i,e in enumerate(ev):
            if abs(e[0]-float(t))<.3: st[i]=s
    return ev,st,rev
if __name__=='__main__':
    for f in sorted(os.listdir('/tmp/i1378j-w/lab')):
        if f.endswith('.json'):
            v=f[:-5]; ev,st,rev=seq(v)
            if ev: print(v,'reveal',rev,' '.join(f"{e[1]}{'' if e[2]=='seen' else '*'}{e[0]:g}/{s}" for e,s in zip(ev,st)))
