import sys,sqlite3,json,statistics as st
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
q=c.execute("select b.name,t,feature,type,payload from event e join bot b using(guid) where subsystem='Prey' and type='end' and feature in('hunt','world_quest') order by t")
wq={};rows=[];seen=set()
import datetime as dt
W={'b':('17:29','17:37:03'),'c':('17:39','17:45:57'),'d':('17:46','23:59')}
for n,t,f,y,p in q:
    p=json.loads(p)
    if p['hunt']!=1 or n[-1] not in 'bcd': continue
    clock=dt.datetime.fromtimestamp(t/1000,dt.UTC).strftime('%H:%M:%S')
    if not W[n[-1]][0]<=clock<W[n[-1]][1] or (f=='hunt' and n in seen): continue
    if f=='hunt': seen.add(n)
    if f=='world_quest': wq.setdefault(n,[]).append(p)
    else: rows.append((n,p,wq.get(n,[])))
g={}
print(f"{'bot':11}{'wave':>5}{'hunt_s':>8}{'hunting_s':>11}{'progress/min':>13}  world quest (result, s, hunt progress from-to)")
for n,p,w in sorted(rows,key=lambda r:(r[0][-1],r[0])):
    if n.endswith('void'): continue
    h=p['hunting_ms']/1000
    print(f"{n:11}{n[-1]:>5}{p['ms']/1000:8.0f}{h:11.0f}{6000/h:13.1f}  "+"; ".join(f"{x['result']}, {x['ms']/1000:.0f}, {x['progress_from']}-{x['progress']}" for x in w))
    k=('d, quest 85% done' if n[-1]=='d' else 'b, quest from zero') if w and w[-1]['result']=='done' else ('b, quest not finished' if w else 'without')
    g.setdefault(k,[]).append((p['ms']/1000,h))
print()
for k,v in g.items(): print(f"{k:24} n={len(v):2} hunt median {st.median(a for a,_ in v):.0f} s, worst {max(a for a,_ in v):.0f} s; hunting median {st.median(b for _,b in v):.0f} s, {6000/st.median(b for _,b in v):.1f} progress/min")
