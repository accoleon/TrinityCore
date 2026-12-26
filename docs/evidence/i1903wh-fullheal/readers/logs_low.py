"""logs_low.py LOG.pkl...: stretches of a living member below 25 percent for 1 s or more in the logs with a Holy Paladin: whether Lay on Hands can have been ready (193 s recovery less 15 s for each armament that faded
or was replaced on the healer and 1 s a Holy Power spent), Forbearance, reach, and what the healer pressed; falls below 50 and 25 a key minute."""
import pickle,sys,bisect,collections as C
from logs_loh import hp,nm
tot=C.Counter(); mins=0; F=C.Counter()
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); pl=d['pl']; h=[i for i,p in pl.items() if p['spec']=='Paladin-Holy']
    if not h: continue
    h=h[0]; H=hp(d); z=d['zero']; T=d['T']; cs=[e for e in T['Casts','Friendlies'] if e['type']=='cast' and e.get('sourceID')==h and not e.get('fake')]; end=cs[-1]['timestamp']; mins+=(end-z)/60000
    loh=[(e['timestamp'],e.get('targetID') if e.get('targetID') in pl else h) for e in cs if e['abilityGameID'] in(633,471195)]
    forb=loh+[(e['timestamp'],e.get('targetID') if e.get('targetID') in pl and e['abilityGameID']==1022 else h) for e in cs if e['abilityGameID'] in(1022,642,204018)]
    red=[(e['timestamp'],15) for e in T['Buffs','Friendlies'] if e.get('targetID')==h and e.get('sourceID')==h and e.get('abilityGameID') in(432496,432502) and e['type'] in('removebuff','refreshbuff')]+[(e['timestamp'],3) for e in cs if nm(d,e['abilityGameID']) in('Word of Glory','Shield of the Righteous','Light of Dawn')]
    def ready(t):
        l=[x for x,_ in loh if x<=t]
        return not l or (t-l[-1])/1000+sum(r for u,r in red if l[-1]<u<=t)>=193
    dead=[(e['timestamp'],e['targetID']) for e in T['Deaths','Friendlies'] if e.get('targetID') in pl]
    for g in pl:
        v=H[g]; s=None; last={50:-1e9,25:-1e9}; p0=100
        for t,p,x,y in v:
            for q in(50,25):
                if p0>=q>p and t-last[q]>10000 and pl[g]['spec'].split('-')[1] not in('Blood','Guardian','Brewmaster','Vengeance'): F[q]+=1; last[q]=t
            p0=p
        for t,p,x,y in v+[(1e15,100,0,0)]:
            if 0<p<25:
                if s is None: s=t; lo=p
                lo=min(lo,p); l=t; continue
            if s is None: continue
            e0=t if t<1e15 else l
            if e0-s>=1000:
                u=[a for a,b in loh if b==g and s<=a<=e0+300]; bar=any(b==g and 0<=s-a<30000 for a,b in forb); died=any(b==g and s<=a<=e0+500 for a,b in dead)
                st='used' if u else 'on recovery' if not ready(s) else 'Forbearance' if bar else 'READY unused'; tot[st+(' died' if died else '')]+=1
                own=[('%+.1f'%((c['timestamp']-s)/1000))+' '+nm(d,c['abilityGameID'])+('*' if c.get('targetID')==g else '') for c in cs if s-500<=c['timestamp']<=e0+300]
                print(d['ref'],'%.0f s'%((s-z)/1000),pl[g]['spec'],'%.1f s, lowest %.0f'%((e0-s)/1000,lo),st,'DIED' if died else '','|',', '.join(own)[:260])
            s=None
print('stretches',dict(tot),'| falls of members but the tank a minute: below 50 %.2f, below 25 %.2f over %.0f min'%(F[50]/mins,F[25]/mins,mins))
