"""From fewer than three alive to the next pack's first blow: tank's place, Avatar's health, creatures alive, party's distance from the tank."""
import base,sec,mark,sys,math
for a in sys.argv[1:]:
    S=base.log(a) if a.isdigit() else [x for x in base.keys(a.split('.')[0]) if x['label']==a.split('.')[1]][0]
    m=mark.marks(S);o=S['from'];R=sec.seconds(S);b=sec.series(S);u3=m['under3'] or m['avatar']
    av=[u for u in b if S['unit'].get(u,(0,''))[1]=='Avatar of Determination'][0]
    print('==',a,{k:round(v or 0) for k,v in m.items()})
    for s in range(int(u3-9),int(m['next']+4),3):
        T=sec.at(S,S['tank'],o+s);h=[x for x in S['pos'].get(av,[]) if x[0]<=o+s and x[4]]
        print(' ',s,'n',R[s]['n'] if s<len(R) else '-','T',T and tuple(round(x) for x in T),'avatar%',round(100*h[-1][3]/h[-1][4]) if h else '-','yd',[round(math.dist(p,T)) if p and T else '-' for g in S['members'] if g!=S['tank'] for p in [sec.at(S,g,o+s)]],[str(S['unit'][u][1])[-8:] for u,(x,y) in b.items() if x<=o+s<=y][:4] if s>u3-1 else '')
