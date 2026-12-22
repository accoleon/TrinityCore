# The Hoardmonger's pulls at +24: state at the pull, the bellows and what covers them, throws, deaths, damage on the boss per 30 s
from common import *
SV={97462:'Rally',98008:'SLT',108280:'HTT'}
OWN={22812,61336,5487,118038,23920,190456,871,31224,5277,1966,115203,122278,122783,132578,322507,1241059,115399,108271,58875,102342,79206,360823}
rows=[]
for P in parties():
    if P['lv']!=24: continue
    hz=[e for e in P['enc'] if 'Hoard' in e[0]]
    dm=[(t,g,k,J(p)) for t,g,k,p,x,y in P['ev']]
    for i,e in enumerate(hz):
        T,E=e[1],e[2]
        q=c.execute(f"select t,json_extract(payload,'$.amount'),type from event where run_id=? and guid in ({P['q']}) and feature='damage' and type='done' and t between ? and ? and json_extract(payload,'$.target_entry')=241812",(R,P['t0']+T*1000-500,P['t0']+E*1000+500)).fetchall()
        q+= [(t,J(p).get('original',0),'w') for t,p in c.execute(f"select t,payload from event where run_id=? and guid in ({P['q']}) and feature='damage' and type in ('white','pet_white') and t between ? and ?",(R,P['t0']+T*1000-500,P['t0']+E*1000+500)) if J(p).get('target_entry')==241812]
        b=C.Counter(int(((t-P['t0'])/1000-T)//30) for t,a,_ in q for _ in [0])
        s=C.Counter()
        for t,a,_ in q: s[int(((t-P['t0'])/1000-T)//30)]+=a or 0
        dps=[round(s[j]/30e3) for j in range(int((E-T)//30))]
        bel=sorted({round(t-T,1) for t,g,k,d in dm if k=='damage.taken' and d['spell'] in(1235125,1234681) and d['kind']=='spell' and T<=t<=E})
        bb=[]
        for x in bel:
            if not bb or x-bb[-1]>5: bb.append(x)
        raid=sorted({(round(t-T,1),SV[d['spell']]) for t,g,k,d in dm if (k=='cooldown.cast' and d['spell'] in(97462,108280) or k=='rotation.cast_unverified' and d['spell']==98008) and T-400<=t<=E})
        slt=[(t,n) for t,n in raid if t<0]; raid=[r for r in raid if r[0]>-15]
        dead=[(round(t-T),P['M'][g]) for t,g,k,d in dm if k=='death.died' and T<=t<=E+1]
        hp={}
        for t,g,k,d in dm:
            if k=='damage.taken' and T-40<t<T+4: hp[P['M'][g]]=round(100*d['hp']/d['max_hp'])
        mana=[round(100*d['mana']/d['mana_max']) for t,g,k,d in dm if k=='pull.power' and d.get('at')=='start' and abs(t-T)<4 and P['M'][g]=='Resto']
        br=[(round(t-T),k) for t,g,k,d in dm if k in('death.resurrection_answer',) and T<t<E]
        print(f"{P['s']} {ARM[P['s']]} pull {i+1} {e[3]} {E-T:.0f}s | dps k/30s {dps} | healer mana {mana}")
        print('    bellows', bb)
        print('    raid   ', raid)
        print('    before ', slt)
        mh,h0,h1=c.execute('select max_health,health_start,health_end from encounter_target where encounter=? and entry=241812',(e[4],)).fetchone()
        cum=lambda x: round(100-100*sum(a or 0 for t,a,_ in q if (t-P['t0'])/1000-T<=x)/mh)
        print('    boss % at 60,120,180,208,240:',[cum(x) for x in(60,120,180,208,240)],'end',round(100*h1/mh))
        own=[(t-T,P['M'][g],d['spell']) for t,g,k,d in dm if k=='cooldown.cast' and d['spell'] in OWN and T<=t<=E]
        print('    own defensives in the 6 s before to 1 s after:',[sum(x-6<=t<=x+1 for t,_,_ in own) for x in bb])
        cov=[]
        for x in bb:
            r=[n for t,n in raid if x-9<=t<=x+3]; cov.append('/'.join(r) or '-')
        print('    cover  ', cov)
        print('    deaths ', dead, 'answers',br)
