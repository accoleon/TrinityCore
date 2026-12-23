"""under.py: seconds a member is under 50 % in combat, split by what the paladin did (the cast that covers each quarter second: from its start to the global cooldown's end), and mana by quarter of the run, both sides"""
import pickle,collections as C,statistics as st,bisect
import ev,keys
HEAL={19750,82326,85673,85222,25914,633,20473};DMG={275773,1241413,415091,432459,432472}
GCD=1.2
def side(n,hp,cs,F,end,dead=lambda m,t:False,down=lambda t:False):
    """hp [(t, member, pct)], cs [(start, spell, on enemy)]"""
    hp.sort(); cs.sort(); cur={}; last={}; i=0; out=C.Counter(); T=0; ts=[c[0] for c in cs]; hits=C.Counter(); spans=0
    for a,b in F:
        t=a
        while t<=min(b,end):
            while i<len(hp) and hp[i][0]<=t: cur[hp[i][1]]=hp[i][2]; last[hp[i][1]]=hp[i][0]; i+=1
            T+=.25; low=[m for m,v in cur.items() if 0<v<50 and not dead(m,t)]
            if low:
                spans+=.25; j=bisect.bisect_right(ts,t)-1; k='nothing, paladin dead' if down(t) else 'nothing'
                if j>=0:
                    s=cs[j]
                    if t-s[0]<(1.7 if s[1]==82326 else GCD): k='heal' if s[1] in HEAL and not s[2] else 'damage' if s[2] or s[1] in DMG else 'other'; hits[k,s[1]]+=.25
                out[k]+=.25
            t+=.25
    m=T/60; print(f"{n}: combat {m:.1f} min; seconds a minute with a member under 50 %: {spans/m:.2f} = "+', '.join(f"{k} {v/m:.2f}" for k,v in out.most_common()),'| damage casts',{s:round(v/m,2) for (k,s),v in hits.most_common() if k=='damage'},'other',{s:round(v/m,2) for (k,s),v in hits.most_common(5) if k=='other'})
    return spans,out,m
L=pickle.load(open('log.pkl','rb')); sp=L['sp']; hp=[]
for e in L['Healing']:
    if e['type']=='heal' and e.get('maxHitPoints') and e['targetID'] in sp: hp.append((e['t'],e['targetID'],100*e['hitPoints']/e['maxHitPoints']))
for e in L['DamageTaken']:
    if e.get('maxHitPoints') and e['targetID'] in sp and e.get('resourceActor')==2: hp.append((e['t'],e['targetID'],100*e['hitPoints']/e['maxHitPoints']))
F=keys.spans([e['t'] for e in L['DamageDone'] if e['sourceID'] in sp]); cs=[(e['t']-(1.4 if e['abilityGameID']==82326 else 0),e['abilityGameID'],e.get('targetID') not in sp and e['abilityGameID'] in(20473,275773,1241413,415091)) for e in L['Casts'] if e['sourceID']==8 and e['type']=='cast']
side('log',hp,cs,F,1823)
r=[(e['t'],e['classResources'][0]['amount']/2500) for e in L['Casts'] if e['sourceID']==8 and e['type']=='cast' for x in e['classResources'][:1] if x['type']==0]
def curve(n,r,end):
    q=[[v for t,v in r if end*k/12<=t<end*(k+1)/12] for k in range(12)]; print(n,'mana %, mean per twelfth',[round(st.mean(x)) if x else None for x in q],'least',round(min(v for t,v in r)),'casts under 30 %%: %.0f %%'%(100*sum(v<30 for t,v in r)/len(r)))
curve('log',r,1823); tot=C.Counter();S=0;M=0
for P in ev.load():
    o=keys.build(P); g=P['g']; hp=[];cs=[];r=[]
    for e in P['ev']:
        t,w,f,y,d=e[:5]
        if f=='damage' and y=='taken' and w in P['mem']: hp.append((t,w,100*d['hp']/d['max_hp']))
        elif f=='heal' and y=='done' and str(d.get('target_guid','')).startswith('Player') and d.get('target_max_hp'): hp.append((t,int(d['target_guid'].split('-')[-1],16),100*d['target_hp']/d['target_max_hp']))
        elif w==g and f=='rotation' and y in('cast_verified','cast_unverified'):
            cs.append((t-(d.get('read_ms') or 0)/1000,d['spell'],bool(d.get('target_entry')))); r.append((t,d['power_before']/2500)) if d.get('power_before') is not None else None
    dd=[(a,b) for a,b in ((t,g2) for t,g2 in o['died'])]
    s,x,m=side(P['s'],hp,cs,o['fights'],o['end'],lambda m,t,dd=dd:any(m==g2 and a<=t<a+60 for a,g2 in dd),lambda t,ps=[(a,next((e[0] for e in P['ev'] if e[1]==g and e[2]=='death' and e[3]=='revived' and e[0]>a),o['end'])) for a,g2 in dd if g2==g]:any(a<=t<b for a,b in ps)); tot.update(x);S+=s;M+=m; curve(P['s'],r,o['end'])
print('ours, all:',round(S/M,2),{k:round(v/M,2) for k,v in tot.items()})
