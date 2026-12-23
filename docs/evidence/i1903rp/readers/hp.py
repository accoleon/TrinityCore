"""tank health, damage taken, Death Strike and resources of the draw"""
import pickle,math,bisect
from collections import Counter,defaultdict
G=[g for g in pickle.load(open('gathers.pkl','rb')) if g['stand'] and g['stand']-g['contact']>=5]
q=lambda x,p=.5:(sorted(x)[min(len(x)-1,int(len(x)*p))] if x else float('nan'))
def hpat(g,t):
    L=[h for h in g['hp'] if h[0]<=t+.3]; return L[-1][1] if L and t-L[-1][0]<4 else None
for side,sel in(('logs',lambda g:g['side']=='logs'),('ours +20',lambda g:g['side']=='ours' and g['lv']==20),('ours +24',lambda g:g['side']=='ours' and g['lv']==24)):
    L=[g for g in G if sel(g)]; n=len(L)
    H=[x for g in L if (x:=hpat(g,g['stand'])) is not None]; low=[min([h[1] for h in g['hp'] if g['contact']<=h[0]<=g['stand']] or [100]) for g in L]
    s5=[min([h[1] for h in g['hp'] if g['stand']<=h[0]<=g['stand']+5] or [100]) for g in L]
    mh=1.78e6
    dps=[sum(x[1]+x[2] for x in g['taken'] if g['contact']<=x[0]<g['stand'])/(g['stand']-g['contact'])/1e3 for g in L]
    dph=[sum(x[1] for x in g['taken'] if g['contact']<=x[0]<g['stand'])/(g['stand']-g['contact'])/1e3 for g in L]
    print(f"{side}: {n} gathers; health at the stand p10 {q(H,.1):.0f} median {q(H):.0f}, under 70 %: {sum(h<70 for h in H)}; lowest in the draw p10 {q(low,.1):.0f} median {q(low):.0f}; lowest in the stand's first 5 s p10 {q(s5,.1):.0f} median {q(s5):.0f}; hits taken k/s with absorbs median {q(dps):.0f} mean {sum(dps)/n:.0f}, health lost k/s median {q(dph):.0f} mean {sum(dph)/n:.0f}")
    B=Counter();N=0;sec=sum(g['stand']-g['contact'] for g in L)
    for g in L:
        for t,s,d in g['casts']:
            if s==49998 and g['contact']<=t<g['stand']:
                h=hpat(g,t-.35); N+=1; B['?' if h is None else '<60' if h<60 else '60-80' if h<80 else '80-95' if h<95 else '95+']+=1
    print('   Death Strikes in the draw',N,f'{10*N/sec:.2f} per 10 s, health before',{k:round(100*v/max(1,N)) for k,v in B.items()})
    RP=[];RU=[];DEF=Counter()
    for g in L:
        near=[]
        for t,s,d in g['casts']:
            if abs(t-g['stand'])<2.5:
                if side=='logs':
                    for c in d.get('classResources',[]):
                        if c['type']==6: near.append((abs(t-g['stand']),'rp',c['amount']/10))
                        if c['type']==5: near.append((abs(t-g['stand']),'ru',c['amount']))
                elif 'power_before' in d: near.append((abs(t-g['stand']),'rp',d['power_before']/10)); near.append((abs(t-g['stand']),'ru',d.get('runes_before')))
        for k,o in(('rp',RP),('ru',RU)):
            z=sorted(x for x in near if x[1]==k and x[2] is not None)
            if z: o.append(z[0][2])
        for s,nm in((55233,'VB'),(49028,'DRW'),(48792,'IBF'),(43265,'DnD'),(48707,'AMS'),(49039,'Lichborne')):
            for a,b,w in((-5,0,'5 s before'),(0,3,'0-3 after')):
                if any(c[1]==s and g['stand']+a<=c[0]<g['stand']+b for c in g['casts']): DEF[nm,w]+=1
    print(f'   at the stand: runic power median {q(RP):.0f} p25 {q(RP,.25):.0f} (n {len(RP)}), runes median {q(RU)} (n {len(RU)})', {f'{a} {b}':f'{100*v//n}%' for (a,b),v in sorted(DEF.items())})
