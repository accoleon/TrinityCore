# what is ready or comes back in the boss's pull: first use after the pull of the long cooldowns, potions, trinkets; health, mana, wait
from common import *
W={132578:'Niuzao',322109:'ToD',115399:'BlackOx',102543:'Incarn',107574:'Avatar',446035:'Bladestorm',13750:'AR',51690:'KSpree',381989:'KIR',1277933:'1277933',108280:'HTT',97462:'Rally'}
for P in parties():
    if P['lv']!=24: continue
    ev=[(t,g,k,J(p)) for t,g,k,p,x,y in P['ev']]
    prevE=None
    for i,e in enumerate([e for e in P['enc'] if 'Hoard' in e[0]]):
        T,E=e[1],e[2]
        f={}
        for t,g,k,d in ev:
            if k=='cooldown.cast' and d['spell'] in W and T<=t<=E: f.setdefault(W[d['spell']],round(t-T))
        pot=[(P['M'][g][:3],round(t-T)) for t,g,k,d in ev if k=='consumable.used' and d.get('category')=='damage_potion' and T-6<=t<=E]
        heal=[(P['M'][g][:3],round(t-T)) for t,g,k,d in ev if k=='consumable.used' and d.get('category')=='heal_potion' and T-6<=t<=E]
        tr=sorted(round(t-T) for t,g,k,d in ev if k=='trinket.used' and T<=t<=T+40)
        power=[(P['M'][g][:3],d) for t,g,k,d in ev if k=='pull.power' and abs(t-T)<6]
        mana=[round(100*d['mana']/d['mana_max']) for n,d in power if n=='Res' and d['mana_max']]
        pp=[d for t,g,k,d in ev if k=='pull.pull' and d['result']=='pulling' and abs(t-T)<3]
        kl=[t for t,g,k,d in ev if k=='pull.kill' and t<T]
        st=[(P['M'][g][:3],k,round(T-t)) for t,g,k,d in ev if k in('recovery.resume_state',) and T-30<t<T and d.get('state')=='go']
        pos=C.Counter(d.get('what') for t,g,k,d in ev if k=='spacing.posture' and T<=t<=T+60)
        print(P['s'],ARM[P['s']][4:],i+1,e[3],'| last kill',round(T-kl[-1]) if kl else None,'s before; wipe to pull',round(T-prevE) if prevE else '-','| mana',mana,'tank hp',[round(d['tank_hp_pct']) for d in pp][:1],'| first use',f)
        print('     trinkets 0-40 s',tr,'| damage potions',pot,'| heal potions',heal,'| stands 0-60 s',{k:v for k,v in pos.items() if k and('stand' in k or 'throw' in k)})
        prevE=E
