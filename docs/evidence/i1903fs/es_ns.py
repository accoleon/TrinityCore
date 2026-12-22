"""i1903es's replay of the recorded healer deaths (its last row: no stand row, potion) with Nature's Swiftness and an instant Healing Wave on the healer.
NS is there 60 s after the healer's last one in the record; it answers DELAY after the healer's health and the hits of the next 2.5 s meet the endangered rows' bands."""
import sys,os; sys.path.insert(0,'/tmp/i1903es'); os.chdir('/tmp/i1903es')
import pickle,collections,replay as R
from classify import *
D={(d['set'],d['run'],d['suf']):d for d in pickle.load(open('hd.pkl','rb'))}
def play(x,S,logged,pot,ns,delay):
    src=x['P']; last=[a for a,ro,k,q in src['pers'] if k=='Combat.rotation.cast_verified' and q.get('spell')==378081 and a<x['t']]
    ready=ns and (not last or x['t']-10000-last[-1]>60000)
    def size(q):
        n=newsize(q,x); a=q['_t']; mel=q['spell']==0 and RAW.get(q['source']) and q['source']!='The Hoardmonger'
        was=('108271' in (q.get('taken_auras') or '')) if mel else any(0<=a-b<=12000 for b in logged)
        if was: n/=.6
        if any(0<=a-b<=12000 for b in S): n*=.6
        return n
    ev=[]; t0=x['t']
    for a,ro,k,_,_,_,q in x['W']:
        if not t0-10000<=a<=t0+5: continue
        if ro=='healer' and k=='Combat.damage.taken' and q['damage']+q['absorbed']>0: q['_t']=a; ev.append((a,1,q))
        elif k=='Combat.heal.done' and q['target'].startswith('Kukokarn'): ev.append((a,0,q))
    gain=0; used=False; due=None; nd=None; nu=not ready
    for i,(a,ty,q) in enumerate(ev):
        mx=q['max_hp'] if ty else q['target_max_hp']
        if due and a>=due and not used: gain+=547000; used=True
        if nd and a>=nd and not nu: gain+=300000; nu=True; x['_ns']=1
        if ty:
            new=size(q); old=q['damage']+q['absorbed']; over=max(0,q['overkill']) if q['killed'] else 0
            gain+=(old-q['absorbed'])-(new-min(new,q['absorbed'])); hp=q['hp']-over+gain
            if hp>mx: gain-=hp-mx; hp=mx
            if 0<hp:
                up=lambda ms: sum(size(z)-min(size(z),z['absorbed']) for b,t2,z in ev if t2 and a<b<=a+ms) if True else 0
                if pot and not used and not due and (hp/mx<.25 or (hp/mx<=.5 and hp-up(3000)<=0)): due=a+300
                p=(hp-up(2500))/mx
                if not nu and not nd and (p<=0 or (hp/mx<=.8 and p<=.2) or (hp/mx<=.5 and p<=.35)): nd=a+delay
        else:
            old=q['target_hp']; gain=min(mx-old,gain+q['overheal']) if gain<0 else min(gain,mx-old); hp=old+gain
        if hp<=0: return True
    return False
def size0(): pass
X=load()
for z in X:
    for a,ro,k,_,_,_,q in z['W']:
        if k=='Combat.damage.taken': q['_t']=a
for x in X: x['d']=D[(x['s'],x['P']['run'],x['P']['suf'])]
for d in D.values(): d['L']=[a for a,q in d['as_']]; d['gated']=R.shifts(d,False)
for pot in(False,True):
    for ns,dl in((0,0),(1,300),(1,700),(1,1200)): print('potion' if pot else 'no potion','NS after %d ms'%dl if ns else 'no NS','deaths left of',len(X),':',sum(play(x,x['d']['gated'],x['d']['L'],pot,ns,dl) for x in X))
