"""What a Feral's rows say in each gap between global cooldowns (0-40 s after the stand) and round casts that struck nobody. gaps.py PKL [verbose]"""
import pickle,sys,collections as C
from tl import N
argv=sys.argv
import gcd
SETS=gcd.SETS
OFFG={'TF','INC','kick','Bark','SI','TRINK','Prowl','HotW','Dash'}
sys.argv=argv
K=pickle.load(open(sys.argv[1],'rb'))
for k in K.values():
    g=[g for g,s in k['members'].items() if s=='Feral'][0]; t0=SETS[sys.argv[1][:-4]][k['name']]
    S=[(r[0]-r[5].get('read_ms',300)/1000-t0,N.get(r[5]['spell'],str(r[5]['spell']))) for r in k['rows'] if r[1]==g and r[2] in('rotation.cast_verified','rotation.cast_unverified')]
    S=sorted(s for s in S if s[1] not in OFFG and -2<=s[0]<=41)
    for a,b in zip(S,S[1:]):
        if b[0]-a[0]>1.4 and 0<=a[0]<40:
            c=C.Counter();tx=[]
            for r in k['rows']:
                t=r[0]-t0
                if r[1]==g and a[0]+.6<t<b[0]+.05:
                    d=r[5]
                    if r[2] in('damage.done','metrics.aura','damage.white','heal.done','damage.taken'): continue
                    key=r[2]+':'+str(d.get('what') or d.get('caller') or d.get('why') or d.get('owner') or '')+':'+str(d.get('spell') if r[2] in('avoid.hazard','rotation.cast_refused','spacing.step_back') else '')
                    c[key]+=1; tx.append((round(t,2),key,{x:d[x] for x in('chosen','target','held_ms','result','reason','walk_yd','victim_out_of_reach','power_now','spell','why','end','hazard_yd','radius') if x in d}))
            print(k['name'],'%.1f %s -> %.1f %s'%(a[0],a[1],b[0],b[1]),dict(c.most_common(7)))
            if len(sys.argv)>2 and sys.argv[2]==k['name']:
                for x in tx[:40]: print('     ',x)
