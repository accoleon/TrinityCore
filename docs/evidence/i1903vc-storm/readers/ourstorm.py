"""ourstorm.py [-v] ARCHIVE..: logstorm.py's measures for our keys: every storm between The Hoardmonger's death and Sentinel of Winter's pull, one block each, with the draw's rows (pause, stop: when,
which leg, yards to the shelter) and each member's shelter. The sums at the end are per archive and per what the draw did."""
import sys,os,math,json,sqlite3,pickle,collections as C,statistics as ST
sys.dont_write_bytecode=True
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from logstorm import shelter,near,WARN,LAST,W
SPEC={250:'Blood',65:'Holy',71:'Arms',262:'Elemental',261:'Subtlety',104:'Guardian',257:'HolyPriest',62:'Arcane',268:'Brewmaster',266:'Demonology'}
v='-v' in sys.argv;OUT=[]
for db in [a for a in sys.argv[1:] if a!='-v']:
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True);tag=os.path.basename(db)[:-7]
    unit={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
    for k,run,ins,s0,end,route in c.execute('select id,run_id,instance_id,started_ms,ended_ms,route from keystone_run order by instance_id').fetchall():
        M={g:(n,sp,ro) for g,n,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
        if not M: continue
        G=','.join(map(str,M));lab=next(iter(M.values()))[0][-2:];T=next(g for g in M if M[g][2]=='tank');Hl=next(g for g in M if M[g][2]=='healer')
        enc=c.execute('select encounter_id,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by 2',(run,ins,s0)).fetchall()
        boss=min((o for e,o,x,r in enc if e==3208),default=(end or s0+2_000_000))
        W0={}
        for t,p in c.execute(f"select t,payload from event_row where run_id=? and instance_id=? and feature='shelter' and t between ? and ? and type in ('hold','target','phase') order by t",(run,ins,s0,boss)):
            p=json.loads(p)
            if p.get('ms_until_wind',0)>0 and p.get('cycle') is not None and p.get('result')!='calm': W0[p['cycle']]=t+p['ms_until_wind']
        ws=[]
        for w in sorted(W0.values()):
            if w<=boss and (not ws or w-ws[-1]>20000): ws.append(w)
        for i,w in enumerate(ws):
            a=w-int(WARN*1000);e=w+int(LAST*1000);S=lambda t:(t-w)/1000
            pos={};hp={}
            for g in M:
                q=c.execute('select t,x/100.0,y/100.0,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,w-14000,w+19000)).fetchall()
                L=[(S(t),x,y) for t,x,y,h,m in q if h];pos[g]={s:near(L,s,1.6) for s in range(-10,16)};hp[g]=[100*h/m for t,x,y,h,m in q if m and a<=t<=e]
            tk=pos[T];sh=[shelter(tk[s]) if tk[s] else None for s in range(-10,16)]
            dd=c.execute(f'select t,guid,target,amount+coalesce(absorbed,0) from damage_done where run_id=? and guid in ({G}) and t between ? and ? and target is not null order by t',(run,w-60000,w+LAST*1000+12000)).fetchall()
            first,last={},{}
            for q,b,x in c.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ?',(run,ins,w-300000,w+25000)):
                if q not in first or b<first[q]: first[q]=b
                last[q]=max(last.get(q,0),x or 1<<60)
            name=lambda q:unit.get(q,(0,'?'))[0]
            fights=[q for q in first if first[q]<a and last[q]>a]
            met=sorted((round(S(first[q]),1),name(q)) for q in first if a<=first[q]<e);after=sorted((round(S(first[q]),1),name(q)) for q in first if e<=first[q]<e+12000)
            hits=[t for t,*_ in dd if a<=t<=e];edge=[a]+hits+[e];gap=max((round((q-p)/1000,1),round(S(p),1)) for p,q in zip(edge,edge[1:]))
            dps=sum(x[3] for x in dd if w<=x[0]<=e)/LAST/1e6;pre=sum(x[3] for x in dd if a-10000<=x[0]<a)/10/1e6
            cy=[]
            for s in(6,9):
                at={}
                for q,x,y,t in c.execute('select unit,x/100.0,y/100.0,t from creature_sample where run_id=? and instance_id=? and t between ? and ?',(run,ins,w+s*1000-1200,w+s*1000+1200)): at[q]=(x,y)
                cy+=[math.dist(at[q],tk[s]) for q in fights if q in at and tk[s]]
            into=next((s-10 for s in range(26) if sh[s] and all(x in(None,sh[s]) for x in sh[s:min(s+4,26)])),None)
            ch=[]
            for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' and t between ? and ? order by t",(run,ins,w-16000,e+15000)):
                p=json.loads(p)
                if p.get('result') in('pause','pause_end','stop'): ch.append((round(S(t),1),p['result'],p.get('why'),p.get('leg'),p.get('legs'),round(p.get('spot_yd',p.get('shelter_yd',0)) or 0),p.get('to_stand')))
            tg=C.defaultdict(list)
            for t,g,p in c.execute(f"select t,guid,payload from event_row where run_id=? and guid in ({G}) and feature='shelter' and type='target' and t between ? and ? order by t",(run,w-20000,e)):
                p=json.loads(p);tg[g].append((round(S(t),1),p.get('via'),p.get('index'),round(p.get('path_yd',0))))
            hw=C.defaultdict(lambda:[0,0])
            for g,x in c.execute(f'select guid,health_removed+coalesce(absorbed,0) from damage_taken where run_id=? and guid in ({G}) and spell=1252825 and t between ? and ?',(run,w-1000,e+2000)): hw[SPEC.get(M[g][1])][0]+=x/1e6;hw[SPEC.get(M[g][1])][1]+=1
            dead=[(round(S(t),1),SPEC.get(M[g][1])) for t,g in c.execute(f"select t,guid from event_row where run_id=? and guid in ({G}) and feature='death' and type='died' and t between ? and ?",(run,a,e+6000))]
            act='none' if not ch else 'pause' if any(x[1]=='pause' and x[0]<11 for x in ch) else 'stop' if any(x[1]=='stop' and x[2]=='shelter' for x in ch) else 'none'
            path=[p for p in tk.values() if p];gone=sum(math.dist(p,q) for p,q in zip(path,path[1:]))
            idx={SPEC.get(M[g][1]):(tg[g][-1][2] if tg[g] else None) for g in M}
            row=dict(set=tag,run=lab,route=route,w=(w-s0)/1000,i=i,act=act,fights=len(fights),met=met,after=after,gap=gap,dps=dps,pre=pre,into=into,shelter=next((x for x in sh[10:21] if x),0),at0=tk[-4],at6=tk[6],cy=cy,gone=gone,ch=ch,idx=idx,dead=dead,
                out={SPEC.get(M[g][1]):sum(1 for s in range(12) if pos[g][s] and not shelter(pos[g][s])) for g in M},dmg={x:(round(y[0],2),y[1]) for x,y in hw.items()},apart={SPEC.get(M[g][1]):round(math.dist(pos[g][6],tk[6])) for g in M if g!=T and pos[g][6] and tk[6]})
            OUT.append(row)
            f=lambda p:'-' if not p else f'({p[0]:.0f},{p[1]:.0f})'
            print(f'{tag} {lab} {route} storm {i+1} at {row["w"]:.0f} {act}: {len(fights)} fight, tank {f(tk[-4])}; in shelter {row["shelter"]} from {into} s; goes {gone:.0f} yd | draw {ch}')
            if v:
                print('   tank',' '.join(f'{s}:{f(tk[s])}/{shelter(tk[s]) if tk[s] else "?"}' for s in range(-10,16,2)))
                print('   met',met,'| 12 s after',after,f'| dealt {pre:.2f} before {dps:.2f} under; no blow {gap[0]} from {gap[1]}; creatures at {[round(x) for x in sorted(cy)]}')
                print('   outside',row['out'],'| Harsh Winds',row['dmg'],'| apart',row['apart'],'| dead',dead,'| shelters',{SPEC.get(M[g][1]):tg[g][-3:] for g in M})
pickle.dump(OUT,open(W+'ourstorm.pkl','wb'))
