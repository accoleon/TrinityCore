"""life.py ours.pkl refs2.pkl: the damage on a Spirit of Hunger, ours at +24 against the references of +20 and higher, over the same split."""
import pickle,sys,collections as C,statistics as st
al=lambda c,t:c['a']<=t and (c['dead'] or c['b'])>=t
def show(name,S,dm,cr,k,deaths=0):
    a=S['a'];b=S['dead'];L=b-a;W=[d for d in dm if a<=d[0]<=b]
    # copies: hits of one player's spell on several creatures within 0.12 s
    g=C.defaultdict(list)
    for d in W:g[d[1],d[2]].append(d)
    one=area=0;by=C.Counter();firsthit={}
    for v in g.values():
        i=0
        while i<len(v):
            j=i;q=set()
            while j<len(v) and v[j][0]-v[i][0]<.12:q.add(v[j][3]);j+=1
            for d in v[i:j]:
                if d[3]==k:
                    if len(q)==1:one+=d[4]
                    else:area+=d[4]
                    by[d[1]]+=d[4]
                    firsthit.setdefault(d[1],d[0]-a)
            i=j
    tot=sum(d[4] for d in W);sp=one+area
    hit3=lambda x:sum(d[4] for d in W if d[3]==k and a+x<=d[0]<a+x+10)/10e6
    n=st.mean(sum(1 for c in cr.values() if al(c,a+s)) for s in range(int(L)))
    T=lambda x:sum(d[4] for d in W if a+x<=d[0]<a+x+10)/10e6
    r=dict(life=L,health=sum(d[4] for d in dm if d[3]==k)/1e6,party=tot/L/1e6,share=100*sp/tot,spirit=sp/L/1e6,one=one/L/1e6,area=area/L/1e6,alive=n,late=st.median(sorted(firsthit.values())[:4]) if firsthit else 0,sp10=[round(hit3(x),2) for x in range(0,int(L),10)],party10=[round(T(x),1) for x in range(0,int(L),10)],deaths=deaths)
    print(name,'life %(life).0f health %(health).1fM party %(party).2fM/s share %(share).0f%% on Spirit %(spirit).2f = one %(one).2f + area %(area).2f | alive %(alive).1f | first hits %(late).1f s | deaths %(deaths)d'%r,'\n      Spirit M/s by 10 s',r['sp10'],'party',r['party10']);return r
if __name__=='__main__':
    K=pickle.load(open(sys.argv[1],'rb'));R=pickle.load(open(sys.argv[2],'rb'))
    A=C.defaultdict(list)
    for x,r in sorted(R.items(),key=lambda i:-i[1]['level']):
        if r['level']<20:continue
        cr={k:dict(a=c['first'],b=c['last'],dead=c['dead'],e=c['entry']) for k,c in r['creatures'].items()}
        dm=[(d[0],d[1],d[2],d[3],d[4]) for d in r['damage']]
        for n,k in enumerate(sorted((k for k,c in cr.items() if c['e']==245855 and c['dead']),key=lambda k:cr[k]['a'])[:2]):
            A['ref%d'%(n+1)].append(show('ref %s +%d Spirit %d'%(x,r['level'],n+1),cr[k],dm,cr,k))
    for i,p in K.items():
        if p['level']!=24:continue
        cr={};dm=[]
        for t,g,d in p['rows']['damage.done']:
            if not d['target_entry']:continue
            c=cr.setdefault(d['target_guid'],dict(e=d['target_entry'],a=t,b=t,dead=None));c['b']=t
            if d['killed']:c['dead']=t
            dm.append((t,p['members'].get(g),d['spell'] or d['kind'],d['target_guid'],d['amount']))
        dt=[t for t,_,_ in p['rows'].get('death.died',[])]
        for n,k in enumerate(sorted((k for k,c in cr.items() if c['e']==245855 and c['dead']),key=lambda k:cr[k]['a'])):
            S=cr[k];q=sum(1 for t in dt if S['a']-5<=t<=S['dead'])
            if S['dead']-S['a']<125:A['ours1' if n==0 else 'ours2'].append(show('%s +24 Spirit %d'%(p['name'],n+1),S,dm,cr,k,q))
    print()
    for k,v in A.items():print(k,len(v),{f:round(st.median(r[f] for r in v),2) for f in('life','health','party','share','spirit','one','area','alive','late')})
