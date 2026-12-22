"""The clean part of each +24 stand: from the first second with 10 creatures struck to the first moment two members are dead (or 70 s). Budget and gaps by cause."""
from common import *
from budget import CH,HARM
import bisect
SKIP={'damage.done','heal.done','timeline.entry','timeline.deadly','timeline.enemy_heal','damage.white','target.threat_hold','heal.learn_cast','heal.projection','metrics.aura','damage.taken'}
def window(s,cap=70):
    h,big,W=crowd(s)
    if not W: return None
    a=W[0][0]; ev=sorted([(x,1) for v in s['dead'].values() for x,y in v]+[(y,-1) for v in s['dead'].values() for x,y in v]); n=0; b=a+cap
    for t,k in ev:
        n+=k
        if t>a and n>=2: b=min(b,t); break
    return a,b
def causes(s,sp):
    a0,b0=window(s); p=[q for q,v in s['who'].items() if v==sp][0]
    R=[r for r in s['raw']['rows'] if r[1]==p]; ts=[r[0] for r in R]
    hz=[];o=None
    for r in R:
        if r[2]=='avoid.hazard':
            if r[5].get('what') in('ground','cone','spot_blocked') or 'source' in r[5]: o=o or r[0]
            elif r[5].get('what')=='clear' and o: hz.append((o,r[0])); o=None
    q=[c for c in s['P'] if c[1]==p and c[3] not in OFF]; g=[b[0]-a[0] for a,b in zip(q,q[1:])]
    out=C.Counter(); T=C.Counter(); L=[]
    dead0=min([d for d,_ in s['dead'][p] if d>a0] or [1e9]); end0=min(b0,dead0); T['sec']=end0-a0
    for i,(c,n) in enumerate(zip(q,q[1:])):
        if not a0<=c[0]<end0: continue
        end=min(n[0],end0); dur=end-c[0]; loc=sorted(x for x in g[max(0,i-6):i+7] if .55<x<1.7); base=loc[len(loc)//4] if loc else 1.0
        use=min(dur,CH.get(c[3],base)); T['harm' if c[3] in HARM[sp] else 'other:'+c[3]]+=use; ex=dur-use
        if ex<=0: continue
        if ex<.3: T['lag']+=ex; continue
        u,v=c[0]+use,end
        W=R[bisect.bisect(ts,u-.1):bisect.bisect(ts,v+.02)]
        oor=any(r[2]=='rotation.cast' and r[5].get('gate')=='out_of_range' for r in W); haz=sum(max(0,min(v,y)-max(u,x)) for x,y in hz)
        near=sum(max(0,min(v,y)-max(u-1.5,x)) for x,y in hz)
        types={r[2] for r in W}; cds={name.get(r[5]['spell']) for r in W if r[2]=='cooldown.cast'}
        nopow=any(r[2]=='rotation.cast_refused' and r[5].get('result')=='SPELL_FAILED_NO_POWER' for r in W)
        sw=any(r[2]=='target.assist' and r[5].get('what')=='attack' for r in W)
        if 'rotation.resurrect' in types and any(r[2]=='rotation.resurrect' and r[5].get('what') in('raised','stop_to_cast') for r in W): k='battle resurrection'
        elif haz>.25*ex or (oor and near>0): k='a walk out of an area (target out of reach: %s)'%('yes' if oor else 'no')
        elif oor and sw: k='walk to a new target'
        elif oor: k='target out of reach'
        elif nopow: k='no power'
        elif cds&{'Incarnation: Avatar of Ashamane','Preparation','Adrenaline Rush','Rallying Cry','Avatar'}: k='round a cooldown: '+'/'.join(map(str,cds))
        elif 'dispel.cast' in types: k='dispel'
        elif any(r[2]=='rotation.interrupt' for r in W): k='kick'
        elif sw: k='new target'
        else: k='other'
        out[k]+=ex; L.append((s['name'],round(u-a0,1),round(ex,1),k,c[3],n[3]))
    return T,out,L
if __name__=='__main__':
    for s in ours():
        w=window(s); print(s['name'],w and (w[0],round(w[1]-w[0],1)),{s['who'][p]:[round(x-w[0],1) for x,_ in v if x>w[0]][:1] for p,v in s['dead'].items() if v} if w else '')
    for sp in('Arms','Feral','Outlaw'):
        T=C.Counter();O=C.Counter();LL=[]
        for s in ours():
            if not window(s): continue
            t,o,l=causes(s,sp); T.update(t);O.update(o);LL+=l
        z=T.pop('sec'); print('==',sp,'living clean seconds %.0f'%z,{k:'%.1f%%'%(100*v/z) for k,v in T.most_common(14)}); 
        for k,v in O.most_common(): print('    %5.1f s %4.1f%%  %s   %s'%(v,100*v/z,k,[x[:3]+x[4:] for x in LL if x[3]==k][:5]))
