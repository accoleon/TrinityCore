"""The deaths replayed under each change, alone and together, with the merged base's hit sizes.
Astral Shift: the whole run is walked again; the projection rows are played on the damage that really came (2.5 s ahead: half the maximum
health, or all the health left). 'stand' = the archived row within 4 s of a stand, at its logged times; 'gated' = no such row.
Potion: 547k at the first moment, 0.3 s after a hit, that health is at the row's line; one per 300 s."""
from classify import *
import ready, bisect
D={(d['set'],d['run'],d['suf']):d for d in pickle.load(open('hd.pkl','rb'))}
LEAD=300
def shifts(d,stand,f=newsize,ahead=2500,share=.5):
    """the Astral Shift times of a policy over the run"""
    logged=[a for a,q in d['as_']]; st=[a for a,q in d['as_'] if q['line'] in(179,182)]
    fake={'t':0}; H=[]
    for a,q in d['hits']:
        n=f(q,fake); 
        if any(0<=a-b<=12000 for b in logged) and not (q['spell']==0 and RAW.get(q['source'])): n/=.6
        elif q['spell']==0 and RAW.get(q['source']) and '108271' in (q.get('taken_auras') or ''): n/=.6
        H.append((a,n/q['max_hp'],min(1,(q['hp']+q['health_removed'])/q['max_hp']),q['absorbed']/q['max_hp']))
    T=[(h[0]-LEAD,0) for h in H]+([(a,1) for a in st] if stand else []); T.sort(); out=[]; ts=[h[0] for h in H]
    for t,k in T:
        if out and t-out[-1]<120000: continue
        if k: out.append(t); continue
        i=bisect.bisect_left(ts,t); s=0; hp=H[i][2] if i<len(H) else 1; ab=0
        while i<len(H) and H[i][0]<=t+ahead: s+=H[i][1]; ab+=H[i][3]; i+=1
        if s-ab>=share or hp-(s-ab)<=0: out.append(t)
    return out
def play(x,S,logged,pot=None,extra=None):
    """dies? S = Astral Shift times, pot = (health line, projected line or None)"""
    def size(q,_):
        n=newsize(q,x); a=q['_t']
        mel=q['spell']==0 and RAW.get(q['source']) and q['source']!='The Hoardmonger'
        was=('108271' in (q.get('taken_auras') or '')) if mel else any(0<=a-b<=12000 for b in logged)
        if was: n/=.6
        if any(0<=a-b<=12000 for b in S): n*=.6
        return n
    ev=[]; t0=x['t']
    for a,ro,k,_,_,_,q in x['W']:
        if not t0-10000<=a<=t0+5: continue
        if ro=='healer' and k=='Combat.damage.taken' and q['damage']+q['absorbed']>0: q['_t']=a; ev.append((a,1,q))
        elif k=='Combat.heal.done' and q['target'].startswith('Kukokarn'): ev.append((a,0,q))
    gain=0; used=False; due=None; hp=1
    for i,(a,ty,q) in enumerate(ev):
        mx=q['max_hp'] if ty else q['target_max_hp']
        if due and a>=due and not used: gain+=547000; used=True
        if ty:
            new=size(q,x); old=q['damage']+q['absorbed']; over=max(0,q['overkill']) if q['killed'] else 0
            gain+=(old-q['absorbed'])-(new-min(new,q['absorbed'])); raw=q['hp']-over; hp=raw+gain
            if hp>mx: gain-=hp-mx; hp=mx
            if pot and not used and not due and 0<hp:
                up=sum(newsize(z,x)-min(newsize(z,x),z['absorbed']) for b,t2,z in ev if t2 and a<b<=a+3000)
                if hp/mx<pot[0] or (pot[1] is not None and hp/mx<=pot[1] and (hp-up)/mx<=pot[2]): due=a+300
        else:
            old=q['target_hp']; gain=min(mx-old,gain+q['overheal']) if gain<0 else min(gain,mx-old); hp=old+gain
        if hp<=0: return True
    return False
if __name__=='__main__':
    X=load()
    for x in X:
        x['d']=D[(x['s'],x['P']['run'],x['P']['suf'])]
    for d in D.values(): d['L']=[a for a,q in d['as_']]; d['cur']=shifts(d,True); d['gated']=shifts(d,False)
    print('Astral Shift casts: logged',sum(len(d['L']) for d in D.values()),'| proxy with the stand row',sum(len(d.get('cur',[])) for d in D.values()),'| without',sum(len(d.get('gated',[])) for d in D.values()))
    import classify
    C=[('hit sizes only',lambda x:(x['d']['L'],None)),
       ('+ projection played, stand row kept',lambda x:(x['d']['cur'],None)),
       ('+ stand row gated',lambda x:(x['d']['gated'],None)),
       ('sizes + potion below 25%',lambda x:(x['d']['L'],(.25,None,None))),
       ('sizes + potion 25% or (50% and projected 0 in 3 s)',lambda x:(x['d']['L'],(.25,.5,0))),
       ('sizes + potion 25% or (60% and projected 10%)',lambda x:(x['d']['L'],(.25,.6,.1))),
       ('gated + potion 25%',lambda x:(x['d']['gated'],(.25,None,None))),
       ('gated + potion 25% or 50%/0',lambda x:(x['d']['gated'],(.25,.5,0)))]
    cl={x['n']:order(x) for x in X}; alive={x['n']:4-len(x['down']) for x in X}
    def cls(x): return 'boss chain' if x['boss'] and cl[x['n']]!='first' else cl[x['n']] if cl[x['n']]!='later' else ('later, fight on' if 'tank' not in x['down'] and alive[x['n']]>=2 else 'later, pull lost')
    for n,f in C:
        r=collections.Counter()
        for x in X: r[cls(x)]+=play(x,f(x)[0],x['d']['L'],f(x)[1]); 
        print(f"{n:52s} left {sum(r.values()):3d} | "+' '.join(f"{k}: {r[k]}" for k in('first','back <15 s','later, fight on','later, pull lost','boss chain')))
    x0=[x['n'] for x in X if cl[x['n']]=='first' and play(x,x['d']['gated'],x['d']['L'],(.25,.5,0))]; print('first left:',x0)
