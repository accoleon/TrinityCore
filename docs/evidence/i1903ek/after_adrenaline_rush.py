# reference/ours outlaw: finisher order after each Adrenaline Rush, and what follows
import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903ek/tree/docs/evidence/i1903ek')
import boss,phase
boss.SP=boss.mc.Spells(db2=True)
def s(n): return ''.join(w[0] for w in n.split()) if ' ' in n else n[:4]
for b in phase.NM:
    ref,T,pl,ab=boss.load_ref("26582959",b); boss.SP.names.update(ab); c=pl['Rogue-Outlaw']['cast']
    for t,x in c:
        if x==13750: print(b,round(t),' '.join(f"{s(boss.SP.name(y))}{q-t:.1f}" for q,y in c if -1.5<q-t<12))
n=0
for x in boss.ours("hoard",24,['/home/accoleon/wowmidnight-runtime/evidence/i1903dj/bots-events-final-w5.sqlite.zst:8,9']):
    if x[0]=='Rogue-Outlaw' and n<5:
        for t,y in x[3]:
            if y==13750 and n<5: n+=1; print('ours',round(t),' '.join(f"{s(boss.SP.name(z))}{q-t:.1f}" for q,z in x[3] if -1.5<q-t<12))
