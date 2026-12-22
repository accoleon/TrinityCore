"""Every healer death: first or later, the cause by the damage of its last 10 s, and the replay with the merged base's hit sizes."""
from model import *
import sys
FAC={'Ravenous Bellow':.88,'Hearty Bellow':.77,'Spoiled Supplies':.89,'Toxic Spores':.89,'Feast of Misery':.89,'Putrid Burst':.89,'Razor Dive':1.17,'Rotten Ground':1.02,'Rotten Supplies':1.02,'Earth Bolt':1.15,'Bonespike Slam':1,'Bonespiked':1}
def newsize(q,x):
    n=q['damage']+q['absorbed']
    if q['spell']==0:
        r=RAW.get(q['source'])
        if not r: return n
        if q['source']=='The Hoardmonger': return n*.75
        v=r*1000*SWING
        if '108271' in (q.get('taken_auras') or ''): v*=.6
        old=n
        if q['source']=='Territorial Matriarch' and old/ (r*1000*SWING) >1.6: v*=1.5
        return min(v,n) if n<v*.4 else v
    return n*FAC.get(NAME.get(q['spell']),1)
def sim(x,size=newsize,span=10,mult=None):
    """(survived, lowest health share): the logged health plus the health the changed hits leave; a heal's overheal fills a deficit"""
    ev=[]
    for a,ro,k,_,_,_,q in x['W']:
        if not x['t']-span*1000<=a<=x['t']+5: continue
        if ro=='healer' and k=='Combat.damage.taken' and q['damage']+q['absorbed']>0: ev.append((a,q))
        elif k=='Combat.heal.done' and q['target'].startswith('Kukokarn'): ev.append((a,q))
    gain=0; low=9
    for a,q in ev:
        if 'health_removed' in q:
            old=q['damage']+q['absorbed']; new=size(q,x)*(mult(a,q,x) if mult else 1)
            over=max(0,q['overkill']) if q['killed'] else 0
            newnet=new-min(new,q['absorbed']); oldnet=old-q['absorbed']
            gain+=oldnet-newnet; mx=q['max_hp']; hp=(q['hp']-over if q['killed'] else q['hp'])+gain
        else:
            mx=q['target_max_hp']; gain=min(mx-q['target_hp'],gain+q['overheal']) if gain<0 else min(gain,mx-q['target_hp']); hp=q['target_hp']+gain
        low=min(low,hp/mx)
        if hp<=0: return False,hp/mx
    return True,low
def cause(x):
    d=collections.Counter()
    for a,q in hits(x,10):
        d[q['source']+' melee' if q['spell']==0 else NAME.get(q['spell'],str(q['spell']))]+=q['damage']+q['absorbed']
    mel=sum(v for k,v in d.items() if k.endswith('melee')); tot=sum(d.values()); 
    return d,mel/tot if tot else 0
def group(x):
    d,m=cause(x); boss=x['boss']
    tankdown='tank' in x['down']
    top=d.most_common(1)[0][0]
    if tankdown and m>=.25: return 'tank dead, its creatures on the healer'
    if m>=.35: return ('boss' if 'Hoardmonger melee' in top or (boss and d.get('The Hoardmonger melee')) else 'creature')+' melee, tank alive'
    if boss and 'Feast of Misery' not in top: return 'boss: '+top
    return top
def order(x):
    if x['back']<=15 : return 'back <15 s'
    if not x['before'] and not x['pullbefore']: return 'first'
    return 'later'
if __name__=='__main__':
    X=load(); T=collections.defaultdict(lambda: collections.Counter())
    chk=sum(not sim(x,size=lambda q,x:q['damage']+q['absorbed'])[0] for x in X); print('replay with the logged sizes reproduces the death:',chk,'of',len(X))
    for x in X:
        g=group(x); s=sim(x); T[g][order(x)]+=1; T[g]['n']+=1; T[g]['left '+order(x)]+=not s[0]; T[g]['left']+=not s[0]
        x['g']=g; x['s']=s
    for g,c in sorted(T.items(),key=lambda k:-k[1]['n']): print(f"{g:45s} n {c['n']:3d} first {c['first']:3d} back {c['back <15 s']:3d} later {c['later']:3d} | left after sizes: first {c['left first']} back {c['left back <15 s']} later {c['left later']}")
    tot=collections.Counter()
    for c in T.values(): tot.update(c)
    print(dict(tot))
    if len(sys.argv)>1:
        for x in X: print(x['n'],x['s'] and x['P']['set'],x['P']['run'],x['P']['suf'],(x['t']-x['P']['t0'])//1000,order(x),'|',x['g'],'| left' if not x['s'][0] else '| lives %.2f'%x['s'][1])
