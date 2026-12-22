import pickle,collections
S=pickle.load(open('state.pkl','rb'))
def av(z): return z['avheal'] is not None and z['avheal'][0]<=10.05
def rate(L): d=sum(x['dead'] for x in L); return f"n {len(L):5} dead {d:4} {100*d/max(1,len(L)):.1f}% | left {sum(1 for x in L if x['logged'] and not x['saved']):3}"
def grp(L,f,lab):
    G=collections.defaultdict(list)
    for x in L: G[f(x)].append(x)
    print('--',lab)
    for k in sorted(G,key=str): print(f'  {str(k):46}',rate(G[k]))
import cursesim
def st(z):
    v=z["m1"]
    if v is None: return "no tick"
    s=cursesim.stacks(v); return (s[0],"AV" if s[1] else "noAV") if s else ("other",round(v,1))
def st_old(z):
    v=z['m1']
    if v is None: return 'no tick'
    s=min([(abs(v-.85**n),n,1) for n in range(9)]+[(abs(v-.909*.85**n),n,0) for n in range(9)])
    return (s[1],'AV' if s[2] else 'noAV') if s[0]<.02 else ('other',round(v,1))
grp(S,st,'max health at the tick')
print('AV heal within 10 s vs max health'); 
print(collections.Counter((av(z),st(z)) for z in S if z['m1'] and st(z)[0] in(0,1)))
grp([z for z in S if av(z)],lambda z:(z['avheal'][1],int(z['avheal'][0]//2)*2),'which heal, how long before')
D=[z for z in S if z['logged'] and not z['saved']]
print('left',len(D))
def cause(z):
    s=st(z); out=[]
    if s=='no tick': return 'no tick'
    if (s[0]=='other' and z['m1']<.8) or (s[0]!='other' and s[0]>=1): out.append('stack')
    if (s[0]!='other' and s[1]=='noAV'): out.append('noAV')
    if z['h1'] is not None and z['m1'] and z['h1']/z['m1']<.85: out.append('low')
    if z['orem']>.15: out.append('other dmg')
    if z['healerdead'] : pass
    return '+'.join(out) or 'full state'
grp(S,cause,'state at first tick')
print(collections.Counter(cause(z) for z in D))
def hd(z):
    last=max([c[0] for c in z['casts']],default=None); return 'no healer cast in 15 s' if last is None else 'healer casts'
grp(S,hd,'healer')
grp(S,lambda z:'dist>40' if (z['dist'] or 0)>40 else 'ok','distance to the healer')
for z in D: print(z['set'],z['run'],z['party'],z['cls'][:3],'t0',z['t0'],'m1',z['m1'] and round(z['m1'],2),'h1',z['h1'] and round(z['h1'],2),'orem',round(z['orem'],2),'av',z['avheal'],'rip',z['rip'],'earth',z['earth'],'dist',z['dist'] and round(z['dist']),'pre',collections.Counter(p[0] for p in z['pre']).most_common(3),round(sum(p[2] for p in z['pre'])/1.1e6,2),'n',z['n'],[ (a,b,(n or '')[:4]) for a,b,n in z['casts'] if a<1])
