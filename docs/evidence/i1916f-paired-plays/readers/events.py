"""events.py W : seconds from login (Pool.login.entered) to the route history, the first guide step and the first quest action; and for every Highgora bot its quest and death rows."""
import sys,sqlite3,json,datetime,statistics
W=sys.argv[1]
QA="((subsystem='Guide' AND feature='quest' AND type IN ('accepted','objective','turned_in')) OR (subsystem='Guide' AND feature='interact'))"
def ms(s): return int(datetime.datetime.strptime(s,'%Y-%m-%d %H:%M:%S').timestamp()*1000)
tot={}
for r in ('r0','r1','r2'):
    for s in ('base','cand'):
        d=f'{W}/{r}/{s}'; t=open(d+'/times.txt').read().split('\n')
        a=ms(' '.join([l for l in t if l.startswith('play from')][0].split()[2:4]))
        b=ms(' '.join([l for l in t if l.startswith('play to')][0].split()[2:4]))
        c=sqlite3.connect(f'file:{d}/logs/bots-events.sqlite?mode=ro',uri=True); run=c.execute('SELECT max(run_id) FROM run').fetchone()[0]
        for g,n in c.execute("SELECT guid,name FROM bot WHERE name LIKE 'Questora%' OR name LIKE 'Highgora%' ORDER BY name").fetchall():
            q=lambda w,cols='t,payload': c.execute(f"SELECT {cols} FROM event_row WHERE run_id={run} AND guid={g} AND {w} ORDER BY t,id LIMIT 1").fetchone()
            login=q("subsystem='Pool' AND feature='login' AND type='entered'")
            if not login: print(r,s,n,'NO LOGIN'); continue
            L=login[0]; after=f"t>={L}"
            sec=lambda x: None if not x else round((x[0]-L)/1000,1)
            row={k:sec(q(f"{after} AND {w}")) for k,w in (('history',"feature='selection' AND type='history'"),('cursor',"feature='cursor' AND type IN ('staged','resumed','started','loaded','set')"),('step',"subsystem='Guide' AND feature='step' AND type='open'"),('quest',QA))}
            tot.setdefault((r,s,n[:8]),[]).append(row)
            if not n.startswith('Highgora'): continue
            st=q(f"{after} AND subsystem='Guide' AND feature='step' AND type='open'")
            p=json.loads(st[1]) if st else {}
            print(f"\n## {r} {s} {n}: login at {round((L-a)/1000)} s of the window; after login: {row}; first step {p.get('guide','').split(chr(92))[-1]} step {p.get('step')} ({p.get('action')})")
            ev=c.execute(f"SELECT t,subsystem,feature,type,x,y,payload FROM event_row WHERE run_id={run} AND guid={g} AND t<={b} AND ((feature='quest' AND type IN ('accepted','turned_in','objectives_done','problem')) OR feature IN ('death','park') OR (feature='selection' AND type='goal_set') OR feature='cursor' OR (feature='step' AND type='open')) ORDER BY t,id").fetchall()
            steps=[]
            for x,sub,f,ty,px,py,pl in ev:
                p=json.loads(pl); rel=round((x-L)/1000)
                if f=='step': steps.append(f"{rel}:{p.get('step')}{(p.get('action') or '?')[:5]}"); continue
                if f=='cursor' and ty=='skipped': continue
                extra={k:p[k] for k in ('quest','xp','killer','source','cause','reason','spell','step') if k in p}
                print(f"  {rel:>5} s {sub}.{f}.{ty} {extra if extra else pl[:110]} at {px and round(px)},{py and round(py)}")
            print('  steps opened (s:step action):',' '.join(steps))
            last=c.execute(f"SELECT subsystem,feature,type,count(*) FROM event_row WHERE run_id={run} AND guid={g} AND t BETWEEN {a} AND {b} AND feature IN ('quest','interact','death','rest','retreat','encounter','executor') GROUP BY 1,2,3 ORDER BY 4 DESC LIMIT 8").fetchall()
            print('  window counts:',', '.join(f'{x[1]}.{x[2]} {x[3]}' for x in last))
print('\n# seconds after login, median (max) [bots without one]\n| round | build | group | history | first step | first quest action |\n|---|---|---|--:|--:|--:|')
for (r,s,grp),v in sorted(tot.items()):
    cell=[]
    for k in ('history','step','quest'):
        x=[z[k] for z in v if z[k] is not None]
        cell.append(f"{statistics.median(x):.1f} ({max(x):.1f}) [{len(v)-len(x)}]" if x else f'- [{len(v)}]')
    print(f'| {r} | {s} | {grp} | '+' | '.join(cell)+' |')
