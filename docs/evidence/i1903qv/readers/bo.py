import pickle,sys
from collections import defaultdict
D='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p'
ent=int(sys.argv[1]);st=int(sys.argv[2])
for a in sys.argv[3:]:
    k,f,t=a.split(':');f=float(f);t=float(t);P=pickle.load(open(f'{D}/{k}.pkl','rb'))
    b=defaultdict(float);o=defaultdict(float);w=defaultdict(lambda:defaultdict(float));hp={}
    for e in P['ev']:
        if e[2]=='damage' and f<=e[0]<t and e[3] in('done','white'):
            p=e[4];s=int((e[0]-f)//st);am=p.get('amount') or p.get('dealt') or p.get('damage') or 0
            q=p.get('target_entry') or p.get('entry')
            (b if q==ent else o)[s]+=am
            w[e[1]][s]+=am if q==ent else 0
    n=int((t-f)//st)+1
    print(k,'boss sum %.0fM'%(sum(b.values())/1e6),'other %.0fM'%(sum(o.values())/1e6))
    print('  boss ',' '.join('%4.1f'%(b[i]/st/1e6) for i in range(n)));print('  other',' '.join('%4.1f'%(o[i]/st/1e6) for i in range(n)))
