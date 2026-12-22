"""Per use of the vessel: capacity and what was absorbed, logs (uses whose 22 s are in the cached Healing pages) and ours (whole keystone)."""
import pickle,collections,sqlite3,json,re,statistics as st
S=1307578
def cov(d,lo,hi):
    tk=[e for e in d['taken'] if lo<=e['t']<=hi and (e.get('absorbed') or 0)>0]; T=[e['t'] for e in d['abs']]
    A=sum(e['absorbed'] for e in tk); B=sum(e['amount'] for e in d['abs'] if lo<=e['t']<=hi); return A and B>=.97*A
tot=[]
for k in (25,24,23,22,21):
    d=pickle.load(open(f'ref-{k}.pkl','rb')); u=[t for t,_,a in d['casts'] if a==1291894]
    r=[]
    for t in u:
        if not cov(d,t,min(t+22,d['end'])): continue
        c=collections.Counter()
        for e in d['abs']:
            if e['abilityGameID']==S and t<=e['t']<=t+23: c[d['players'][e['targetID']]['spec'].split('-')[1]]+=e['amount']
        r.append(sum(c.values())); print(k,round(t),len(c),round(sum(c.values())/1e3),{a:round(b/1e3) for a,b in c.items()})
    tot+=r; print(k,'uses',len(u),'end',round(d['end']),'per min',round(len(u)/d['end']*60,2),'gaps',[round(b-a) for a,b in zip(u,u[1:])],'refresh',sum(e['type']=='refreshbuff' for e in d['buffs'] if e['abilityGameID']==S))
print('LOGS per use',sorted(round(x/1e3) for x in tot),'mean',st.mean(tot))
