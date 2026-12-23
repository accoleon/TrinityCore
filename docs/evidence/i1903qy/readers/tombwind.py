"""tombwind.py: each landed Glacial Tomb against the next wind: how many tombs land how long before it, and the ticks members out of shelter took"""
import sys,math,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
h=C.Counter();tk=C.Counter();walk=C.defaultdict(list)
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    ev,mem=P['ev'],P['mem']
    ho=sorted(e[0] for e in ev if e[2]=='shelter' and e[3]=='hold'); w=[]
    for t in ho:
        if not w or t-w[-1]>25: w.append(t)
    lands=sorted(e[0] for e in ev if e[2]=='timeline' and e[3]=='enemy_cast' and e[4].get('spell')==1241463)
    for t in w:
        l=[x for x in lands if 0<t-x<12]
        n=[e for e in ev if e[2]=='shelter' and e[3]=='hold' and 0<=e[0]-t<3 and not e[4].get('sheltered')]
        tick=sum(1 for e in ev if e[2]=='damage' and e[3]=='taken' and e[4].get('spell') in(1252825,'Harsh Winds') and t-1<e[0]<t+12)
        if l: b=int(t-max(l)); h[b]+=1; tk[b]+=len(n); print(S,P['s'],round(t),'land -%.1f'%(t-max(l)),[(mem[e[1]][:4],round(e[4].get('spot_yd') or -1),e[4].get('victim')) for e in n])
print(sorted(h.items()),sorted(tk.items()))
