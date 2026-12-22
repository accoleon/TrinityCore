"""The healer's potion row (264_restoration.dsl: half health or less and a projected loss within 2.5 s of all the health left) on the
recorded healer deaths of i1903es, with its replay (run in /tmp/i1903es): the loss read before the rule (a hit at its size without Astral
Shift 108271, standing or not) and after it (40 percent off while the shift stands as the hit is taken). Shifts by the rows' proxy."""
import sys; sys.path.insert(0,'/tmp/i1903es')
from net import *
import replay
def play2(x,S,logged,mode):
    def full(q):
        n=base(q,x); mel=q['spell']==0 and RAW.get(q['source']) and q['source']!='The Hoardmonger'
        was=('108271' in (q.get('taken_auras') or '')) if mel else any(0<=q['_t']-b<=12000 for b in logged)
        return n/.6 if was else n
    stands=lambda a,now=None:any(0<=a-b<=12000 and (now is None or b<=now) for b in S)
    ev=[]; t0=x['t']
    for a,ro,k,_,_,_,q in x['W']:
        if not t0-10000<=a<=t0+5: continue
        if ro=='healer' and k=='Combat.damage.taken' and q['damage']+q['absorbed']>0: q['_t']=a; ev.append((a,1,q))
        elif k=='Combat.heal.done' and q['target'].startswith('Kukokarn'): ev.append((a,0,q))
    gain=0; used=None; due=None
    for a,ty,q in ev:
        mx=q['max_hp'] if ty else q['target_max_hp']
        if due and a>=due and not used: gain+=547000; used=due
        if ty:
            new=full(q)*(.6 if stands(a) else 1); old=q['damage']+q['absorbed']; over=max(0,q['overkill']) if q['killed'] else 0
            gain+=(old-q['absorbed'])-(new-min(new,q['absorbed'])); hp=q['hp']-over+gain
            if hp>mx: gain-=hp-mx; hp=mx
            if mode and not due and 0<hp<=.5*mx:
                up=0
                for b,t2,z in ev:
                    if t2 and a<b<=a+2500: n=full(z)*(.6 if mode=='after' and stands(b,a) else 1); up+=n-min(n,z['absorbed'])
                if up>=hp: due=a+300
        else:
            old=q['target_hp']; gain=min(mx-old,gain+q['overheal']) if gain<0 else min(gain,mx-old); hp=old+gain
        if hp<=0: return True,used,bool(used) and stands(used)
    return False,used,bool(used) and stands(used)
for nm,F,sets in (('dd df dg dn','/tmp/i1903es/hd.pkl',SETS),('dj (held out)','/tmp/i1903es/hd_dj.pkl',['dj'])):
    DD=pickle.load(open(F,'rb')); K={(d['set'],d['run'],d['suf']):d for d in DD}
    for d in DD: d['L']=[a for a,q in d['as_']]; d['gated']=shifts(d,False)
    X=load(sets); R=[]
    for x in X:
        d=K[(x['s'],x['P']['run'],x['P']['suf'])]; R.append({m:play2(x,d['gated'],d['L'],m) for m in (None,'before','after')})
    print('==',nm,len(X),'recorded healer deaths')
    for m in (None,'before','after'):
        print(f"  {'no potion' if m is None else m:10s} deaths left {sum(r[m][0] for r in R):3d} | potions {sum(bool(r[m][1]) for r in R):3d}, with Astral Shift standing {sum(r[m][2] for r in R):3d}, of those on a hit the shift alone carried {sum(r[m][2] and not r[None][0] for r in R):3d}")
