"""nanea_ours.py DIR DB:RUN SUFFIX..: the same table for our parties, a line a fight, and the deaths"""
import sys,os,statistics as st
D=sys.argv.pop(1); sys.path.insert(0,D+'/r'); from heart import *
med=lambda v: round(st.median(v),2) if v else None
S=sys.argv[2:]
for lv in (20,24):
    n=0;F=[];B=C.Counter();E=C.Counter();I=C.Counter();raw=C.defaultdict(list);amt=C.defaultdict(list);tot=C.Counter();secs=0;first=C.defaultdict(list);gap=C.defaultdict(list);tk=[];hits=C.Counter();life=[]
    for s in S:
        P=party(s)
        if not P or P['lv']!=lv: continue
        P['end']+=300e3 if not P['na'] else 0
        R=rows(P,['damage','death','rotation'])
        z=[t for t,m,f,ty,d,x,y in R if f=='damage' and 244889 in (d.get('target_entry') if ty in('done','white') else None,d.get('source_entry') if ty=='taken' else None)]
        if not z: print(s,'no fight'); continue
        # contacts more than 25 s apart are two pulls
        fights=[[z[0],z[0]]]
        for t in z:
            if t-fights[-1][1]>25: fights.append([t,t])
            fights[-1][1]=t
        for a,b in fights:
            if b-a<20: continue
            n+=1; F.append(b-a); secs+=b-a; ev=[(( t-P['T'])/1e3,ty,json.loads(p)) for t,ty,p in c.execute("select t,type,payload from event where run_id=? and feature='timeline' and type in('enemy_cast_begin','enemy_cast') and t between ? and ? and payload like '%\"caster_entry\":244889,%'",(r,P['T']+a*1e3-500,P['T']+b*1e3))]
            ev=[e for e in ev if e[2]['instance_id']==P['inst']]
            for sp in (1290205,1296722,1309925):
                q=[e[0] for e in ev if e[1]=='enemy_cast_begin' and e[2]['spell']==sp]; B[sp]+=len(q); E[sp]+=sum(1 for e in ev if e[1]=='enemy_cast' and e[2]['spell']==sp)
                if q: first[sp].append(q[0]-a); gap[sp]+=[v-u for u,v in zip(q,q[1:])]
            k=0; TT=C.defaultdict(list); dead=[]
            for t,m,f,ty,d,x,y in R:
                if not a-1<=t<=b+1: continue
                if f=='damage' and ty=='taken' and d.get('spell') in(1290205,1247366,1247367,1309931,1297778,1246687):
                    sp=d['spell']; raw[sp].append(d['original']); amt[sp].append(d['health_removed']+d['absorbed']); tot[sp]+=d['original']; k+=sp==1247367
                    if sp==1309931: TT[d['source_guid']].append((t,m))
                elif f=='death' and ty=='died': dead.append(f'{t-a:.0f}{m}')
            tk.append(k)
            for v in TT.values(): hits[max(C.Counter(m for _,m in v).values())]+=1; life.append(v[-1][0]-v[0][0])
            print(s,f'+{lv} at {a:.0f} {b-a:.0f} s, ticks {k}, totems {len(TT)}, deaths {dead}')
    if not n: continue
    print(f'+{lv}: {n} fights, seconds {med(F)} {sorted(round(f) for f in F)}')
    for sp,nm in ((1290205,'Lightning Bolt'),(1296722,'Earthquake'),(1309925,'Volatile Totem')): print(f'{nm} begun {B[sp]} done {E[sp]} first {med(first[sp])} gap {med(gap[sp])}')
    for sp in raw: print(f'{sp} hits {len(raw[sp])} ({60*len(raw[sp])/secs:.1f} a minute) raw {med(raw[sp])/1e3:.0f}k taken+absorbed {med(amt[sp])/1e3:.0f}k; raw total a minute {60*tot[sp]/secs/1e6:.2f}M')
    print('patch ticks a fight',sorted(tk),'totem hits a player',sorted(hits.items()),'life first to last hit',med(life))
