"""The landed swings of a training dummy on a bot with and without Fortifying Brew 120954 standing. Usage: dummy_hits.py <bots-events.sqlite> <bot>"""
import sqlite3,json,statistics as st,collections,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); g=c.execute('select guid from bot where name=?',(sys.argv[2],)).fetchone()[0]; G=collections.defaultdict(list)
for t,p in c.execute("select t,payload from event where guid=? and subsystem='Combat' and feature='damage' and type='taken'",(g,)):
    q=json.loads(p); x=q['damage']+q['absorbed']
    if q.get('source_entry')==225982 and q['spell']==0 and x>0: G['120954' in (q.get('taken_auras') or '')].append(x)
for k in (False,True): print('under Fortifying Brew' if k else 'without it',len(G[k]),'swings, median',st.median(G[k]),sorted(G[k]))
print('ratio',round(st.median(G[True])/st.median(G[False]),3))
