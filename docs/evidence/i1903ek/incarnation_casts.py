import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903ek/tree/docs/evidence/i1903ek')
import boss,phase
boss.SP=boss.mc.Spells(db2=True)
DB=['/home/accoleon/wowmidnight-runtime/evidence/i1903dj/bots-events-final-w5.sqlite.zst:8,9']
print("REF")
for b in phase.NM:
    ref,T,pl,ab=boss.load_ref("26582959",b); boss.SP.names.update(ab)
    c=pl['Druid-Feral']['cast']
    for t,s in c:
        if s==102543: print(b,round(t),[(round(x-t,1),boss.SP.name(y)[:16]) for x,y in c if -2<x-t<9])
print("OURS"); n=0
for x in boss.ours("hoard",24,DB):
    if x[0]!='Druid-Feral': continue
    for t,s in x[3]:
        if s==102543 and n<9:
            n+=1; print(round(t),[(round(q-t,1),boss.SP.name(y)[:16]) for q,y in x[3] if -2<q-t<9])
