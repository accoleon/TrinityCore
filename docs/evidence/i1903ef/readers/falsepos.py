"""How much of a fight the new window (`party_hit_ms(25)` 0 to 7000, or ticking) covers, from the timeline's logged entries (i1903dn run 3,
i1903df): the seconds the healer's damage spells are held, and at which casts."""
import sqlite3,json,collections,re
B={'Tre':1099296,'Sae':1050258,'Kuk':1146948,'Tuf':1198916}
for d,rs in(('dn','3'),('df','2,3')):
    c=sqlite3.connect(f'{d}.sqlite'); n=collections.Counter(); sec=collections.defaultdict(set); comb=collections.defaultdict(set)
    for r,t,p in c.execute(f"select run_id,t,payload from event where run_id in ({rs}) and feature='timeline' and type='entry' and payload like '%\"added\"%'"):
        p=json.loads(p); hit=0; first=None; last=0
        for m,sh,imp,h,tot,dur in re.findall(r'(\w+) share ([\d.]+) impact_ms (\d+) hit ([\d.]+) total ([\d.]+) hits [\d.]+ duration_ms (\d+)',p['targets']):
            if m[:3] in B and float(sh)==1 and float(tot)>=.25*B[m[:3]]: hit+=1; last=max(last,int(imp)+int(dur))
        if hit>=2:
            n[(p['caster'],p['spell_name'],p['source'])]+=1
            for s in range(t//1000,(t+last)//1000+1): sec[(r,p['party'])].add(s)
    for r,t,p in c.execute(f"select run_id,t,payload from event where run_id in ({rs}) and feature='timeline' and type='entry'"):
        p=json.loads(p); comb[(r,p['party'])].add(t//1000)
    print(d,'window seconds',sum(map(len,sec.values())),'seconds with a timeline change',sum(map(len,comb.values())),n.most_common(12))
