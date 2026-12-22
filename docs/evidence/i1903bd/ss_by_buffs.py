import json,re,statistics as st,collections,sys
spell=int(sys.argv[1]) if len(sys.argv)>1 else 193315
d=json.load(open('ref-hoard.json'));ev=d['events']
ref=[e for e in ev if e['sourceID']==5 and e['abilityGameID']==spell and e['hitType']==1 and e['targetID']==28]
ap=4080
print('REF n',len(ref),'median unmit',st.median(e['unmitigatedAmount'] for e in ref), 'per AP', round(st.median(e['unmitigatedAmount'] for e in ref)/ap,3))
grp=collections.defaultdict(list)
KEY={13750:'AR',1214935:'TT',1214934:'DT',315341:'BtE',441326:'FF',441786:'EB'}
for e in ref:
    b=set(int(x) for x in e['buffs'].strip('.').split('.') if x)
    grp[tuple(v for k,v in KEY.items() if k in b)].append(e['unmitigatedAmount'])
for k,v in sorted(grp.items()): print('  ref',k,len(v),st.median(v))
allb=collections.Counter()
for e in ref: allb.update(int(x) for x in e['buffs'].strip('.').split('.') if x)
print('  ref buff share',{k:round(v/len(ref),2) for k,v in allb.most_common()})
DONE=re.compile(r"DmgDone caster \d+ owner (Saedragliax\S*) spell %d eff 0 type \d+ .* ap (\d+) apcoef \S+ flat (\d+) pctDone (\S+) pre \d+ post (\d+) spellmodMul (\S+) mods\[(.*)\]"%spell)
TAK=re.compile(r"DmgTaken victim (\d+) spell %d type \d+ in (\d+) takenMod (\S+) out (\d+)"%spell)
CR=re.compile(r"CritRoll caster (Saedragliax\S*) spell %d target (\d+) chance \S+ crit (\w+)"%spell)
ours=collections.defaultdict(list); rows=[]
for fn in ('w1.log','w2.log'):
    L=open(fn,errors='replace').read().splitlines()
    for i,l in enumerate(L):
        m=DONE.search(l)
        if not m: continue
        t=TAK.search(L[i+1]) if i+1<len(L) else None
        if not t or t.group(1) not in ('241812','241813'): continue
        # crit: nearest previous CritRoll with target != 0
        crit=None
        for j in range(i-1,max(0,i-8),-1):
            c=CR.search(L[j])
            if c and c.group(2)!='0': crit=c.group(3)=='true'; break
        if crit: continue
        rows.append((int(m.group(2)),float(m.group(4)),float(m.group(6)),float(t.group(3)),int(t.group(4)),m.group(7)))
print('OURS n',len(rows),'median out',st.median(r[4] for r in rows),'median ap',st.median(r[0] for r in rows),'per AP',round(st.median(r[4]/r[0] for r in rows),3))
print('  pctDone',collections.Counter(r[1] for r in rows).most_common(4))
print('  takenMod',collections.Counter(r[3] for r in rows).most_common(4))
g=collections.defaultdict(list)
for r in rows: g[r[5]].append(r[4]/r[0])
for k,v in sorted(g.items(),key=lambda x:-len(x[1]))[:10]: print('  ours',k,len(v),round(st.median(v),3))
