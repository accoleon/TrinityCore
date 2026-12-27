"""result.py DIR... : per play directory (play.sh's output) the open-world bots' quests, experience and deaths, the row lock's effect, waits for the database, stalls by cause and the state before and after the restart."""
import sys,sqlite3,re,os,json,glob,subprocess,datetime
Q="SELECT guid FROM bot WHERE name LIKE 'Questora%' OR name LIKE 'Highgora%' OR name LIKE 'Stopgora%'"
def ms(s): return int(datetime.datetime.strptime(s,'%Y-%m-%d %H:%M:%S').timestamp()*1000)
for d in sys.argv[1:]:
    print('\n##',d); t=open(d+'/times.txt').read()
    a=ms(re.search(r'play from (\S+ \S+)',t)[1]); b=ms(re.search(r'play to (\S+ \S+)',t)[1])
    c=sqlite3.connect(f'file:{d}/logs/bots-events.sqlite?mode=ro',uri=True); run=c.execute('SELECT max(run_id) FROM run').fetchone()[0]
    w=f"run_id={run} AND t BETWEEN {a} AND {b}"
    ow=[g for g,in c.execute(Q)]; g='('+','.join(map(str,ow))+')'
    one=lambda s:c.execute(s).fetchone()[0]
    print('open-world bots staged',len(ow),'| active in the play',one(f"SELECT count(DISTINCT guid) FROM event_row WHERE {w} AND guid IN {g}"),'| maps',one(f"SELECT count(DISTINCT map) FROM event_row WHERE {w} AND guid IN {g}"))
    for n,cond in (('new, level 1',"LIKE 'Questora%'"),('higher levels',"LIKE 'Highgora%'")):
        gg=f"(SELECT guid FROM bot WHERE name {cond})"
        lv=one(f"SELECT total(m-n) FROM (SELECT max(level) m,min(level) n FROM event_row WHERE {w} AND guid IN {gg} AND level>0 GROUP BY guid)")
        print(f"  {n}: quests turned in",one(f"SELECT count(*) FROM event_row WHERE {w} AND guid IN {gg} AND subsystem='Guide' AND feature='quest' AND type='turned_in'"),'| levels gained',lv,
          '| deaths',one(f"SELECT count(*) FROM event_row WHERE {w} AND guid IN {gg} AND feature='death' AND type='died'"),'| stopped',one(f"SELECT count(*) FROM event_row WHERE {w} AND guid IN {gg} AND feature='park' AND type='parked'"))
    print('  stops of the Stopgora bots:',[(datetime.datetime.fromtimestamp(x/1000).strftime('%T.%f')[:-3]) for x, in c.execute(f"SELECT t FROM event_row WHERE run_id={run} AND feature='park' AND type='parked' AND guid IN (SELECT guid FROM bot WHERE name LIKE 'Stopgora%') ORDER BY t")])
    print('  party members died',one(f"SELECT count(*) FROM event_row WHERE {w} AND guid NOT IN {g} AND feature='death' AND type='died'"),'| routes loaded',one(f"SELECT count(*) FROM event_row WHERE {w} AND subsystem='Guide' AND type='loaded'"))
    print('lock:',*[l.strip() for l in open(d+'/lock.txt') if 'locked' in l or 'released' in l],sep='\n  ')
    # the BOTPERF windows of the play and its stalls
    lo,hi=[int(open(f'{d}/line.{k}').read()) for k in ('from','to')]
    S=open(d+'/logs/Server.log',errors='replace').read().split('\n')
    for name,cond in (('staging',f"t<{a}"),('play',f"t BETWEEN {a} AND {b+60000}")):
        best={}
        for p, in c.execute(f"SELECT payload FROM event_row WHERE run_id={run} AND subsystem='Debug' AND feature='perf' AND type='window' AND {cond}"):
            p=json.loads(p)
            if p['timer'].startswith(('sync_db','route_load')):
                x=best.setdefault(p['timer'],[0,0,0,0]); x[0]+=p['calls']; x[1]=max(x[1],p['max_us']); x[2]+=p['total_us']; x[3]+=p['max_us']>50000
        print(f'\n{name}: database calls on the servers\' threads (BOTPERF windows)\n\n| timer | calls | longest ms | total ms | windows over 50 ms |\n|---|--:|--:|--:|--:|')
        for k,x in sorted(best.items()): print(f'| {k} | {x[0]} | {x[1]/1000:.1f} | {x[2]/1000:.1f} | {x[3]} |')
    open(d+'/play.log','w').write('\n'.join(S[lo:hi])); print()
    print(subprocess.run([sys.executable,'-I',os.path.dirname(os.path.abspath(__file__))+'/stalls.py',d+'/play.log'],capture_output=True,text=True).stdout)
    # MySQL recorder
    W=[json.loads(l) for l in open(d+'/dbwatch.jsonl')]; W=[r for r in W if a<=r['t']*1000<=b]
    print('MySQL recorder:',len(W),'samples in the play, with a lock wait',sum('wait' in r for r in W))
    seen=set()
    for r in W:
        for k in ('wait','slow','done'):
            for x in r.get(k,[]):
                f=x.split('\t'); key=(k,f[0],f[-1][:60])
                if 'SLEEP' in x and k!='wait' or key in seen: continue
                seen.add(key); print('  ',datetime.datetime.fromtimestamp(r['t']).strftime('%T'),k,x[:330])
    # the restart
    print('restart: rows that differ, before the stop -> stopped -> started')
    for f in sorted(glob.glob(d+'/stopped/*.txt')):
        n=os.path.basename(f); A,B,C=[open(f'{d}/{k}/{n}').read().split('\n')[:-1] for k in ('before-stop','stopped','started')]
        print(f'  {n[:-4]}: rows {len(A)}/{len(B)}/{len(C)}, changed by the stop {len(set(A)^set(B))}, by the start {len(set(B)^set(C))}')
    c2=sqlite3.connect(f'file:{d}/logs2/bots-events.sqlite?mode=ro',uri=True); r2=c2.execute('SELECT max(run_id) FROM run').fetchone()[0]
    rows={int(l.split('\t')[0]):l.split('\t')[1:4] for l in open(d+'/stopped/route.txt')}; ok=bad=0
    for guid,p in c2.execute(f"SELECT guid,payload FROM event_row WHERE run_id={r2} AND feature='cursor' AND type='resumed' GROUP BY guid HAVING min(id)"):
        p=json.loads(p); r=rows.get(guid)
        if r and r[0].replace('\\\\','\\')==p['guide'] and (int(r[1])==p['step'] or r[2]==str(p.get('zygor_step'))): ok+=1
        else: bad+=1; print('   resumed elsewhere:',guid,r,p['guide'],p['step'])
    print('  cursors resumed after the start at the stored guide and guide step:',ok,'| elsewhere:',bad)
    print('  bot logins after the start:',c2.execute(f"SELECT count(DISTINCT guid) FROM event_row WHERE run_id={r2} AND type='entered'").fetchone()[0],'| finder seats adopted:',c2.execute(f"SELECT count(*) FROM event_row WHERE run_id={r2} AND payload LIKE '%seat_adopted%'").fetchone()[0])
