"""tomblife.py: how long a Glacial Tomb holds: from the landing of the cast to the last blow on each Tomb, against the logs (first to last blow)"""
import sys,json,statistics as st,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
def q(n,v): v.sort(); print(n,len(v),'tombs median %.1f s, 75%% %.1f, 90%% %.1f, longest %.1f'%(st.median(v),v[int(.75*len(v))],v[int(.9*len(v))],v[-1]))
for f,n in(('/tmp/qy/ref21.json','log+21'),('/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/ref.json','log+24')):
    U={}
    for x in json.load(open(f))['done']:
        if x[2]==246591: U.setdefault(x[3],[x[0],x[0]])[1]=x[0]
    q(n,[b-a for a,b in U.values()])
for S in('qr','qf'):
  for lv in(20,24):
    v=[]
    for P in mj.load(f'/tmp/qw/{S}/p'):
        if P['lv']!=lv: continue
        L=sorted(e[0] for e in P['ev'] if e[2]=='timeline' and e[3]=='enemy_cast' and e[4].get('spell')==1241463); U={}
        for e in P['ev']:
            if e[2]=='damage' and e[3]=='done' and e[4].get('target_entry')==246591: U.setdefault(e[4]['target_guid'],[e[0],e[0]])[1]=e[0]
        for a,b in U.values():
            l=[x for x in L if x<=a+.5]
            if l: v.append(b-l[-1])
    q(f'{S} +{lv}',v)
