import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903ek/tree/docs/evidence/i1903ek')
import boss,phase
boss.SP=boss.mc.Spells(db2=True)
def show(rows,cast,nm,n):
    r=[(y[0],y[2]/1e3,y[4]) for y in rows if y[5]==nm and y[1]==1244079]
    tf=[round(t,1) for t,s in cast if boss.SP.name(s)=="Tiger's Fury"]; inc=[round(t,1) for t,s in cast if s==102543]
    print('  TF',tf[:12],'INC',inc); print('  ',' '.join(f"{t:.1f}:{a:.0f}{'*' if c else ''}" for t,a,c in r[:n]))
for b,nm in phase.NM.items():
    ref,T,pl,ab=boss.load_ref("26582959",b); boss.SP.names.update(ab); print(b); show(pl['Druid-Feral']['dmg'],pl['Druid-Feral']['cast'],nm,40)
k=0
for x in boss.ours("hoard",24,['/home/accoleon/wowmidnight-runtime/evidence/i1903dj/bots-events-final-w5.sqlite.zst:8,9']):
    if x[0]=='Druid-Feral' and k<4: k+=1; print(); show(x[2],x[3],"The Hoardmonger",26)
