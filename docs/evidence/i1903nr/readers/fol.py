"""fol.py: Flash of Light in the recorded keys and the log: the target, whether a beacon stood on it; and in the recorded keys what the new heal choice would have taken (standing beacons on Elemental and
Subtlety as the new rows put them, Beacon of the Savior not recorded), from the last health readings: a bearer within 20 points of urgency while nobody else is under 50 %"""
import ev,keys,collections as C
n=C.Counter();B=('Elemental','Subtlety')
U=lambda h:1.5*(100-h)
for P in ev.load():
    o=keys.build(P);cur={}
    for e in P['ev']:
        t,w,f,y,d=e[:5]
        if t>o['end']: break
        if f=='damage' and y=='taken' and w in P['mem']: cur[w]=100*d['hp']/d['max_hp']
        elif f=='heal' and y=='done' and str(d.get('target_guid','')).startswith('Player') and d.get('target_max_hp'):
            m=int(d['target_guid'].split('-')[-1],16)
            if w==P['g'] and d['spell']==19750 and m in P['mem']:
                before={**cur,m:max(1,100*(d['target_hp']-d['effective'])/d['target_max_hp'])}; r=P['mem'][m]; n['casts']+=1; n['recorded: old bearer (tank, Subtlety)']+=r in('Blood','Subtlety'); n['recorded target would bear a new beacon']+=r in B
                alive={k:v for k,v in before.items() if v>0 and k in P['mem']}
                best=m; bon=[k for k,v in alive.items() if P['mem'][k] in B and v<90]
                if r not in B and bon:
                    b=max(bon,key=lambda k:U(alive[k]))
                    if alive[best]>=50 and U(alive[best])-U(alive[b])<=20: best=b
                n['new choice on a bearer']+=P['mem'][best] in B
            cur[m]=100*d['target_hp']/d['target_max_hp']
print(dict(n)); print('log: 197 casts, a standing beacon or Beacon of the Savior on 133 (moc.py)')
