"""entries.py: damage a creature-second by entry and spell, scaled to +24, on the tank (raw) and the others (raw, together), with deaths, per set."""
import pickle,collections as C,json,sqlite3,sys
W='/home/accoleon/wowmidnight-runtime/evidence/i1903nv/w'
mult=lambda k:1.07**max(min(k,10)-1,0)*1.1**max(k-10,0)
def one(s):
    F=pickle.load(open(f'{W}/f_{s}.pkl','rb')); c=sqlite3.connect(f'file:{W}/raw/{s}.sqlite?mode=ro',uri=True)
    names=dict(c.execute('select name,guid from bot'))
    sec=C.Counter(); dm=C.defaultdict(lambda:[0,0,0,0,0,0]); 
    starts={}
    for f in F:
        if f['boss']: continue
        for u,l in f['life'].items(): sec[l[2]]+=max(0,min(l[1],f['o']['fight_s'])-max(0,l[0]))*mult(f['level'])/mult(24)
        role={m.split(':')[0]:m.split(':')[1] for m in f['d']['members'].split()}
        t1=f['t1'];t0=t1-int(f['o']['fight_s']*1000)
        for m,ro in role.items():
            for (p,) in c.execute("select payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='damage' and type='taken'",(names[m],t0,t1)):
                q=json.loads(p)
                if not (q.get('source_guid') or '').startswith(('Creature','Vehicle')): continue
                lost=q['health_removed']+q.get('overkill',0); raw=lost+q.get('absorbed',0)+q.get('staggered',0)
                a=dm[q['source_entry'],q['spell']]; i=0 if ro=='t' else 1
                a[i]+=raw; a[2+i]+=1; a[4]=max(a[4],raw/mult(f['level'])*mult(24) if i else 0); a[5]+=bool(q.get('killed'))
    return s,sec,dict(dm)
if __name__=='__main__':
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(4) as ex: R=list(ex.map(one,['no','nb','mj','ky']))
    pickle.dump(R,open(W+'/ent.pkl','wb'))
    tot=C.Counter()
    for s,sec,dm in R:
        for k,v in dm.items(): tot[k]+=v[0]+v[1]
    seen=set()
    for (e,sp),v in sorted(tot.items(),key=lambda x:(x[0][0],-x[1])):
        if not any(dm.get((e,sp)) and sec[e]>20 for _,sec,dm in R): continue
        if v<3e7: continue
        row=[]
        for s,sec,dm in R:
            a=dm.get((e,sp),[0]*6); n=max(sec[e],1); row.append(f'{a[0]/n/1e3:5.0f} {a[1]/n/1e3:5.0f} {a[4]/1e3:5.0f} D{a[5]}')
        print(e,sp,[round(x[1][e]) for x in R] if e not in seen else '', ' | '.join(row)); seen.add(e)
