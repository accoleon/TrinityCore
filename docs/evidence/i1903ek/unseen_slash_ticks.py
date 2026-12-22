# Unseen Slash bleed: ticks after each slash, direct-normalised
import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903ek/tree/docs/evidence/i1903ek')
import boss,phase
boss.SP=boss.mc.Spells(db2=True)
def show(rows,nm,n=60):
    r=[(y[0],y[1],y[2]/1e3,y[4]) for y in rows if y[5]==nm and y[1] in(1263890,1271863)]
    print(' '.join(f"{'S' if s==1263890 else 't'}{t:.1f}:{a:.0f}{'*' if c else ''}" for t,s,a,c in r[:n]))
ref,T,pl,ab=boss.load_ref("26582959","hoard"); show(pl['Druid-Feral']['dmg'],"The Hoardmonger",90)
k=0
for x in boss.ours("hoard",24,['/home/accoleon/wowmidnight-runtime/evidence/i1903dj/bots-events-final-w5.sqlite.zst:8,9']):
    if x[0]=='Druid-Feral' and k<3: k+=1; print(); show(x[2],"The Hoardmonger")
