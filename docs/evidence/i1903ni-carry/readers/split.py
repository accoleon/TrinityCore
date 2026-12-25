# keys of the waves on the last two builds, split by whether a Spirit of Hunger 245855 fought the party between the gather's first blow and the boss's
import sqlite3,statistics as S,sys
from res import run,LOG
G={True:[],False:[]}
for f in sys.argv[1:]:
    d=sqlite3.connect(f); r=d.execute("select max(run_id) from keystone_run").fetchone()[0]
    for x in run(f):
        st=d.execute("select started_ms from keystone_run where run_id=? and instance_id=?",(r,x['inst'])).fetchone()[0]
        hp=d.execute("select max(c.end_hp) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241812",(r,x['inst'])).fetchone()[0]
        n=d.execute("select count(*) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=245855 and c.begin_ms<? and coalesce(c.end_ms,9e15)>?",(r,x['inst'],st+x['pull']*1000,st+x['first']*1000+2500)).fetchone()[0]
        L=LOG[x['route']]; G[n>0].append((x['window']/L[0],x['others']/L[1],x['deaths'],x['route'])); print(f,x['route'],x['inst'],'spirit' if n else '-',f"window {x['window']} ({x['window']/L[0]:.2f}) others {x['others']} ({x['others']/L[1]:.2f}) deaths {x['deaths']}",'wiped once' if hp else '')
for k,v in G.items(): print('Spirit of Hunger in the gather' if k else 'none',len(v),'keys: window / log median %.2f worst %.2f'%(S.median(a[0] for a in v),max(a[0] for a in v)),'others / log median (+20 routes) %.2f'%S.median([a[1] for a in v if a[3]!='blood']),'keys with a death',sum(a[2]>0 for a in v),'deaths',sum(a[2] for a in v))
