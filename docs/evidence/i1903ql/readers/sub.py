from w import *
for s in('no','qf'):
  for P in mj.load(s+'/p',['aa','ab','ba','bb','bc','bd']):
    m={v:k for k,v in P['mem'].items()}
    A=C.defaultdict(C.Counter);cs=C.Counter();sp=C.Counter();S={}
    for t,g,f,y,d,_,_ in P['ev']:
        if t>520:break
        q=int(t//20)*20
        if f=='damage' and y=='done' and d.get('target_entry'): A[P['mem'].get(g)][q]+=d['amount']/20e6
        if g==m['Subtlety'] and y=='cast_verified':cs[q]+=1; 
        if g==m['Subtlety'] and f=='rotation' and y.startswith('cast_') and 1: pass
    print(s,P['s'],'\n'.join(k[:4]+' '+' '.join('%.1f'%A[k][q] for q in range(0,520,20)) for k in('Subtlety','Arms','Elemental','Blood')))
    print('subcasts',[cs[q] for q in range(0,520,20)])
