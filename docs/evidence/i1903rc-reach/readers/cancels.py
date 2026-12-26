"""The healer's heals cut short with less than 1 s left: by what, on whom, at what health, what the hazard would have cost the healer.
And the shelter orders that send a member to another shelter too late, with the hazard that covered its own.  usage: cancels.py DB..."""
import sqlite3,json,sys,collections as C,statistics as S,bisect
HE=(257,256,264,65,105,270,1468); cut=[]; all_=C.Counter(); late=[]; surge=[]; re_=C.Counter(); keys=0
for p in sys.argv[1:]:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]; nm=p.split('/')[-1][:-7]
    for k,i,st,rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(rn,)).fetchall():
        keys+=1; M={g:(s,n) for g,s,n in d.execute('select guid,spec,name from keystone_member where keystone_run=?',(k,))}; by={n:g for g,(s,n) in M.items()}
        h=next((g for g in M if M[g][0] in HE),None)
        hp=C.defaultdict(list)
        for t,g,a,b in d.execute('select t,guid,hp,max_hp from member_sample where run_id=? and instance_id=? and t>=? order by t',(rn,i,st)): hp[g].append((t,100*a/max(1,b)))
        def at(g,t):
            L=hp[g]; j=bisect.bisect(L,(t,1e9))-1; return L[j][1] if j>=0 else -1
        H=d.execute("select t,payload from event_row where run_id=? and instance_id=? and guid=? and (feature='heal' and type='cast' or type='blow_heal' and payload like '%\"what\":\"cast\"%') order by t",(rn,i,h)).fetchall()
        T=[x[0] for x in H]
        for t,g,pl in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='avoid' and type='hazard' and t>=? order by t",(rn,i,st)):
            j=json.loads(pl)
            if j['what'] in('cancel_cast','finish_cast') and g==h:
                b=bisect.bisect(T,t)-1; c=json.loads(H[b][1]) if b>=0 and t-T[b]<4000 else None
                if not c or c['spell']!=j['spell']: continue
                tg=by.get(c['target']); all_[j['what'],j['left_ms']<1000]+=1
                if j['left_ms']<1000 and j['what']=='cancel_cast': cut.append((nm,k,(t-st)//1000,j['spell'],j['left_ms'],j.get('source'),c['target'],at(tg,t),at(h,t),min([v for x,v in hp[tg] if t<x<t+4000] or [-1])))
        O=C.defaultdict(list)
        for t,g,pl in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='shelter' and type='target' and t>=? order by t",(rn,i,st)):
            j=json.loads(pl); O[g,j.get('cycle')].append((t,j))
            if j.get('via')=='hazard' and j['result']=='picked' and not j['in_time'] and j['path_yd']>20:
                cov=[json.loads(x[0]) for x in d.execute("select payload from event_row where run_id=? and guid=? and feature='avoid' and type='hazard' and t between ? and ?",(rn,g,t-1500,t+300))]
                cov=[c for c in cov if c['what'] in('ground','strike','carried','impact')]
                late.append((nm,k,(t-st)//1000,M.get(g,('?',))[0],round(j['path_yd']),j['eta_ms'],j['ms_until_wind'],cov[-1].get('spell') if cov else '?',min([v for x,v in hp[g] if t<x<t+15000] or [-1])))
        for v in O.values(): re_[min(9,len(v))]+=1
        for pl, in d.execute("select payload from event_row where run_id=? and instance_id=? and feature='dispel' and type='ended' and t>=?",(rn,i,st)):
            j=json.loads(pl)
            if j['aura']==1239860: surge.append(j['age_ms']/1000)
print('keys',keys,'heals of the healer at a hazard',dict(all_)); lo=[c for c in cut if 0<=c[7]<60]
print('cut with less than 1 s left',len(cut),'on members under 60%:',len(lo),'by',C.Counter(c[5] for c in lo).most_common(8)); print('healer health then, median',S.median(c[8] for c in lo) if lo else '-','; the member fell under 20% within 4 s:',sum(0<=c[9]<20 for c in lo))
for c in lo: print('  ',*[round(v) if isinstance(v,float) else v for v in c])
surge.sort(); print('Cryo Surge stands, s: median %.1f 75th %.1f 90th %.1f of %d'%(S.median(surge),surge[int(.75*len(surge))],surge[int(.9*len(surge))],len(surge)))
print('orders to another shelter over 20 yd away that come too late',len(late),'by the cover',C.Counter(l[7] for l in late).most_common()); print('lowest health within 15 s: median %d, under 20%%: %d'%(S.median(l[8] for l in late) if late else 0,sum(l[8]<20 for l in late)))
for l in late: print('  ',*[round(v) if isinstance(v,float) else v for v in l])
print('shelter orders a member gets in one cycle',sorted(re_.items()))
