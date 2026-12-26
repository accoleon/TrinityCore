"""feast.py DB...: the Spirit of Hunger in the first gather: its fight, its health by 10 s, its Feast of Misery channels and their damage beside every other blow in the channel, deaths. usage: python3 feast.py a.sqlite"""
import sqlite3,sys,json,collections as C,os
SP={268:'Brewm',62:'Arcan',65:'Holy',266:'Demon',261:'Subtl'}
for p in sys.argv[1:]:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    un={r[0]:r[1] for r in d.execute('select id,name from unit')}
    for k,i,st,lv in d.execute("select id,instance_id,started_ms,level from keystone_run where run_id=? and route='log-24460440'",(rn,)).fetchall():
        sp={g:SP.get(s,s) for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}; S=lambda t:(t-st)/1000
        sh=[(S(b),S(e) if e else 0,h,u) for u,b,e,h in d.execute('select unit,begin_ms,end_ms,end_hp from creature_combat where run_id=? and instance_id=? and begin_ms<? order by begin_ms',(rn,i,st+130000)) if un.get(u)=='Spirit of Hunger'][:1]
        u=sh[0][3]; H={}
        for t,h,m in d.execute('select t,hp,max_hp from creature_sample where run_id=? and instance_id=? and unit=? and t between ? and ?',(rn,i,u,st,st+130000)):
            H[int(S(t)//10*10)]=round(100*h/m) if m else 0
        T=sorted({round(S(t),1) for t, in d.execute('select t from damage_taken where run_id=? and instance_id=? and spell=1238725 and t between ? and ?',(rn,i,st,st+130000))}); ch=[]
        for t in T:
            if not ch or t-ch[-1][1]>2.5: ch.append([t,t])
            ch[-1][1]=t
        out=[]
        for a,b in ch:
            v=C.Counter(); o=C.Counter()
            for t,g,s,hr,ab,m in d.execute('select t,guid,spell,health_removed,absorbed,max_hp from damage_taken where run_id=? and instance_id=? and t between ? and ?',(rn,i,st+a*1000-200,st+b*1000+200)):
                if g in sp and sp[g]!='Brewm' and m: (v if s==1238725 else o)[sp[g]]+=100*((hr or 0)+(ab or 0))/m
            out.append(f"{a:.0f}-{b:.0f} feast {({q:round(x) for q,x in v.items()})} other {({q:round(x) for q,x in o.items()})}")
        de=[f"{S(t):.0f} {sp[g]}" for t,g in d.execute('select t,guid from damage_taken where run_id=? and instance_id=? and killed>0 and t between ? and ? order by t',(rn,i,st,st+150000)) if g in sp]
        print(os.path.basename(p)[:2],k,f'+{lv} Spirit {sh[0][0]:.0f} to {sh[0][1]:.0f}',H,'deaths',de[:5]); 
        for x in out: print('     ',x)
