"""every shield, per member spec: absorbed a minute of combat, absorbed per hit, hits a minute; logs over the spans whose Healing pages are cached, ours whole pull to the Hoardmonger."""
import sys; sys.path.insert(0,'/tmp/gq/gl')
from common import *
import re
S={'BrM':'Brewmaster','Resto':'Restoration','Feral':'Feral','Arms':'Arms','Outlaw':'Outlaw'}
L={}; NM={}; lm=collections.Counter()
for k in (25,24,23,22,21):
    d=pickle.load(open(f'ref-{k}.pkl','rb')); NM.update(d['names'])
    A=collections.Counter(); B=collections.Counter()
    for e in d['taken']: A[int(e['t']//10)]+=e.get('absorbed') or 0
    for e in d['abs']: B[int(e['t']//10)]+=e['amount']
    ok={b for b in A if A[b]>0 and B[b]>=.95*A[b]}; ct=collections.Counter()
    for e in d['taken']:
        if int(e['t']//10) in ok: ct[(e['targetID'],int(e['t']))]=1
    for i,p in d['players'].items():
        sp=p['spec'].split('-')[1]; sh=next((a for a,b in S.items() if b==sp and not(sp=='Restoration' and p['cls']!='Shaman')),None)
        if not sh: continue
        lm[(k,sh)]=len(ok)/6
        for e in d['abs']:
            if e['targetID']==i and int(e['t']//10) in ok:
                q=L.setdefault((sh,e['abilityGameID']),{}).setdefault(k,[0,0,0]); q[0]+=e['amount']; q[1]+=1; q[2]=max(q[2],e['amount'])
O={}; om=collections.Counter()
for n in P24:
    r=ours(n); om['m']+=r.hoard/60
    act={int(e[0]//10) for e in r.d['ev'] if e[2]=='damage/taken' and 0<=e[0]<=r.hoard and e[5]['absorbed']}; om['c']+=len(act)/6
    for e in r.d['ev']:
        if e[2]=='damage/taken' and e[1] in r.role and 0<=e[0]<=r.hoard:
            sh={'Tank':'BrM'}.get(r.role[e[1]],r.role[e[1]])
            for a,b in re.findall(r'(\d+):(\d+)',e[5]['absorbs']):
                q=O.setdefault((sh,int(a)),[0,0,0]); q[0]+=int(b); q[1]+=1; q[2]=max(q[2],int(b))
print('minutes with a shield used: logs',{k:round(v,1) for k,v in lm.items()},'ours',round(om['c'],1))
print('spec shield | logs k/min (each log) hits/min mean k max k | ours')
for key in sorted(set(L)|set(O)):
    sh,sp=key; l=L.get(key,{}); o=O.get(key); ks=[k for (k,s) in lm if s==sh]; M=sum(lm[(k,sh)] for k in ks)
    tl=[sum(v[i] for v in l.values()) for i in (0,1)]; a=tl[0]/M/1e3; b=o[0]/om['c']/1e3 if o else 0
    if max(a,b)<3: continue
    flag='' if a and 2/3<=b/a<=1.5 else ' <<'
    print(f"{sh:6s} {NM.get(sp,'?')} {sp} | {a:.0f} {[round(l[k][0]/lm[(k,sh)]/1e3) if k in l else 0 for k in sorted(ks)]} {tl[1]/M:.1f} {tl[0]/max(1,tl[1])/1e3:.0f} {max([v[2] for v in l.values()] or [0])/1e3:.0f} | "+(f"{b:.0f} {o[1]/om['c']:.1f} {o[0]/o[1]/1e3:.0f} {o[2]/1e3:.0f}" if o else '0')+flag)
