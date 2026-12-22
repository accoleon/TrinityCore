from classify import *
X=load(); T=collections.Counter(); rows=[]
for x in X:
    P=x['P']; t=x['t']
    as_=[a for a,ro,k,q in P['pers'] if k.startswith('Combat') and q.get('spell')==108271 and a<=t+50]
    pot=[(a,q) for a,ro,k,q in P['pers'] if k=='Items.consumable.used' and a<=t]
    heal=[a for a,q in pot if q.get('category')=='heal_potion']
    since=(t-as_[-1])/1000 if as_ else 999
    asst='up' if since<=12 else 'cooldown' if since<120 else 'ready'
    # health path: seconds from last >=80% to death, health before the killing hit
    H=[]
    for a,ro,k,_,_,_,q in x['W']:
        if a>t+5: break
        if ro=='healer' and k=='Combat.damage.taken' and q['damage']+q['absorbed']>0: H.append((a,min(1,(q['hp']+q['health_removed'])/q['max_hp']),q['hp']/q['max_hp']))
    h=[z for z in H if z[0]>=t-10000]
    before=h[-1][1] if h else None
    lead=None
    for a,b,c in reversed(h[:-1]):
        if c>=.8: break
        lead=(t-a)/1000
    low35=[(t-a)/1000 for a,b,c in h if c<.35 and a<t]
    alive=4-len(x['down'])
    tank='tank' not in x['down']
    cls='boss chain' if x['boss'] and order(x)!='first' else order(x) if order(x)!='later' else ('later, fight on' if tank and alive>=2 else 'later, pull lost')
    x['cls']=cls; x['as']=asst; x['pot']=(not heal or t-heal[-1]>300000); x['alive']=alive; x['low35']=max(low35) if low35 else 0; x['lead']=lead or 0; x['hb']=before
    rows.append(x)
if __name__=='__main__':
    print('classes',collections.Counter(x['cls'] for x in X)); print('potion rows',collections.Counter((q.get('category'),k) for x in X for a,ro,k,q in x['P']['pers'] if k.startswith('Items')).most_common(10))
    for c in ('first','back <15 s','later, fight on','later, pull lost','boss chain'):
        L=[x for x in X if x['cls']==c]
        print(f"{c}: {len(L)} | Astral Shift {dict(collections.Counter(x['as'] for x in L))} | heal potion ready {sum(x['pot'] for x in L)} | health before the last hit med {med([x['hb'] or 0 for x in L]):.2f} | below 35% before the end {sum(x['low35']>=1 for x in L)} for 1 s or more | hit {sum(x['lead']>=2 for x in L)} from 2 s or more | left by sizes {sum(not sim(x)[0] for x in L)}")
        print('    ',collections.Counter(group(x) for x in L).most_common()); print('     left',collections.Counter(group(x) for x in L if not sim(x)[0]).most_common())
