import sqlite3,json,sys,collections,re
db,ids,ref=sys.argv[1],[int(x) for x in sys.argv[2].split(',')],sys.argv[3]
R=collections.defaultdict(dict); sp=None
for l in open(ref):
    m=re.match(r"-- (\S+): abilities",l)
    if m: sp=m[1]; continue
    m=re.match(r"(\d+)\s+(.+?)\s{2,}([\d.]+)\s+(\S+)",l)
    if sp and m: R[sp][int(m[1])]=(m[2],float(m[3]),l)
S={'Tufla':'Druid-Feral','Tretr':'Warrior-Arms','Saedr':'Rogue-Outlaw','Viado':'Monk-Brewmaster','Kukok':'Shaman-Restoration'}
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); nm=dict(c.execute("select guid,name from bot"))
N=collections.defaultdict(collections.Counter); T=collections.Counter()
for e in ids:
    run,o,en=c.execute("select run_id,opened_ms,ended_ms from encounter where id=?",(e,)).fetchone()
    g=[x for x, in c.execute("select guid from encounter_player where encounter=?",(e,))]; q=','.join(map(str,g))
    d=[t for t, in c.execute(f"select t from event where run_id=? and feature='death' and type='died' and guid in ({q}) and t between ? and ? order by t",(run,o+1000,en))]
    f=d[0] if d else en
    for g_ in g: T[nm[g_][:5]]+=(f-o)/60000
    for g_,p in c.execute(f"select guid,payload from event where run_id=? and feature='rotation' and type in('cast_verified','cast_unverified') and guid in ({q}) and t between ? and ?",(run,o-1500,f)):
        p=json.loads(p)
        if p.get('reason') and 'not' in str(p.get('reason')): continue
        N[nm[g_][:5]][p['spell']]+=1
for k in ('Tufla','Tretr','Saedr'):
    r=R[S[k]]; print('==',S[k],'casts/min ours',round(sum(N[k].values())/T[k],1),'ref',round(sum(v[1] for v in r.values()),1))
    for s in sorted(set(N[k])|{x for x in r if r[x][1]>0},key=lambda s:-max(N[k][s]/T[k],r.get(s,(0,0))[1]))[:26]:
        print(f"  {s:8d} {r.get(s,('?',0))[0]:28.28s} ours {N[k][s]/T[k]:5.2f} ref {r.get(s,(0,0))[1]:5.2f}")
