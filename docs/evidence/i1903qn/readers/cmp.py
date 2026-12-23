import sys,json; sys.path.insert(0,'r'); import mj,collections as C,statistics as st
sp=(1234734,1234681,1235125,1234846,1245593,1235129,1234021,1235405,1,0)
R=json.load(open('ref.json'))
a,b=237.3,491.1
print("ref taken")
def show(rows,L,label,who,alive):
    # rows: spec,spell,amt(total incl absorb),absorbed,max
    print("==",label)
    for w in who:
        t=C.defaultdict(list)
        for r in rows:
            if r[0]==w: t[r[1]].append(r)
        print(f"  {w[:7]:8}"," | ".join(f"{k}: {len(v)/alive[w]*60:.1f}/min avg {sum(x[2] for x in v)/len(v)/1e3:.0f}k ({100*sum(x[2]/x[4] for x in v)/len(v):.0f}%) {sum(x[2] for x in v)/alive[w]/1e3:.1f}k/s" for k in sp if (v:=t.get(k))), "all %.1fk/s"%(sum(x[2] for v in t.values() for x in v)/alive[w]/1e3))
W=["Blood","Holy","Arms","Elemental","Subtlety"]
rr=[(r[1],r[3],r[4]+r[5],r[5],r[7] or 1e6) for r in R['taken'] if a<=r[0]<=b]
show(rr,b-a,"log +24 254 s",W,{w:b-a for w in W})
import keys
G=C.defaultdict(list); AL=C.Counter()
for s in ("qf","no","po"):
    for P in mj.load("h/"+s):
        if P['lv']!=24: continue
        for e in P['enc']:
            if e[0]!="The Hoardmonger": continue
            died={g:t for t,g in reversed(keys.build(P)['died']) if e[1]<=t<=e[2]}
            f=min(list(died.values())+[e[2]])
            rows=[(P['mem'][x[1]],x[4].get('spell') or 1,(x[4].get('health_removed') or 0)+(x[4].get('absorbed') or 0),x[4].get('absorbed') or 0,x[4].get('max_hp') or 1e6) for x in P['ev'] if x[2]=='damage' and x[3]=='taken' and e[1]<=x[0]<=f and (x[4].get('source_entry') in (241812,) )]
            k=e[3] if s=='qf' else s
            if s=='po' and P['s'] in('bd',): continue
            G[k]+=rows
            for w in W: AL[k,w]+=f-e[1]
for k,v in G.items(): show(v,0,k+" until the first death",W,{w:AL[k,w] for w in W})
