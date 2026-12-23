"""shgather.py: every seek for shelter that finds the puller drawing a gather or closing its pack at a stand off its spot. Recorded: when it reaches a shelter, its seconds in the wind before that, Arms' lost seconds (off.py) from the seek to the
calm. Rule (`BotShelterPlan::SeekInGather`): it leaves for the spot with the order; its arrival is the order's own walk time (`eta_ms`), its seconds in the wind the rest after the wind starts."""
import pickle,ev
from far3 import S
sec=pickle.load(open('off.pkl','rb'))
print(f"{'key':5}{'seek':>6}{'wind':>7}{'state':>9}{'eta':>6}{'arrives':>9}{'rule':>6}{'wind s':>8}{'rule':>6}{'Arms lost':>10}")
for g in('rga','rgb'):
    A=[0,0,0]
    for k in sorted(S):
        if k[:3]!=g: continue
        G=[]; st=None; seeks=[]
        for t,s,n,by,X,Y,z,p in ev.rows(k,"feature='shelter' or (feature='pull' and type='chain')"):
            if n.endswith('pull.chain'):
                r=p.get('result'); st='draws' if r=='begin' else 'closes' if r=='stand' else None if r in('gathered','tank_health','timeout','joined') else st
            elif s!='Blood': continue
            elif n.endswith('shelter.target') and p['result']=='picked': seeks.append(dict(t=t,wind=t+p['ms_until_wind']/1000,calm=t+p['ms_until_calm']/1000,st=st,eta=p['eta_ms']/1000,arr=None))
            elif n.endswith('shelter.arrive') and seeks: seeks[-1]['arr']=t
        W=[]
        for q in seeks:
            if W and abs(W[-1]['wind']-q['wind'])<3: W[-1]['arr']=W[-1]['arr'] or q['arr']; continue
            W.append(q)
        for q in W:
            if not q['st']: continue
            arr=q['arr'] or q['calm']; rule=min(arr,q['t']+q['eta']); a=max(0,arr-q['wind']); b=max(0,rule-q['wind'])
            l=sum(r[4] for r in sec[g] if r[0]==k and q['t']<=r[1]<=q['calm'])
            print(f"{k[2:]:5}{q['t']:6.0f}{q['wind']:7.0f}{q['st']:>9}{q['eta']:6.1f}{arr-q['t']:9.1f}{rule-q['t']:6.1f}{a:8.1f}{b:6.1f}{l:10.1f}"); A[0]+=a; A[1]+=b; A[2]+=l
    print(g,[round(x,1) for x in A])
