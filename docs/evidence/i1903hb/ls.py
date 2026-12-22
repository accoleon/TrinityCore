"""loss by phase: first tag -> turn back (regroup), turn back -> +5 s; swings, landed, from behind; stagger ticks; attackers on tank; speed"""
from g import *
import statistics as S,math,collections as C
T=[]
for q in gathers(1):
    R=q['R'];tk=q['tank'];b=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='begin' and t>=q['t0']-1]
    t0=b[0];reg=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='regroup' and t>=t0][0]
    st=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='stand' and t>=t0];st=st[0] if st and st[0]<reg+30 else reg+12
    row=[q['run']+q['party']]
    for a,e in((t0,reg),(reg,reg+5)):
        h=[d for t,g,k,x,y,d in R if g==tk and k=='damage.taken' and a<=t<e]
        sw=[d for d in h if d['kind']=='melee'];la=[d for d in sw if d['outcome'] in('normal','crit','crushing','block')or d['damage']>0]
        mx=max([d['max_hp'] for d in h] or [1])
        f=C.Counter()
        for d in h: f['swing' if d['kind']=='melee' else 'stagger' if d['spell']==124255 else str(d.get('spell_name') or d['spell'])]+=100*d['health_removed']/mx
        row.append((round(e-a,1),'sw%d land%d behind%d'%(len(sw),len(la),sum(not d['front'] for d in sw)),{k:round(v) for k,v in f.most_common(5)}))
    on=[(t-t0,d['on_tank'],d['fighting'],d['near']) for t,g,k,x,y,d in R if k=='pull.stand_pack' and t0<=t<=reg]
    # path yards and mean speed, stopped seconds
    P=[(t,x,y) for t,g,k,x,y,d in R if g==tk and x and t0<=t<=st]
    stop=0;yd=0
    for a,c in zip(P,P[1:]):
        L=math.dist(a[1:],c[1:]);yd+=L
        if c[0]-a[0]>.15 and L/(c[0]-a[0])<1: stop+=c[0]-a[0]
    print(row,'on_tank',[o[1] for o in on][::3],'yards %.0f stopped %.1f to stand %.1f'%(yd,stop,st-t0)); T.append((reg-t0,row[1][2],row[2][2],yd,stop,st-t0,st-reg))
for n,i in(('draw',1),('back5',2)):
    ks=C.Counter()
    for r in T:
        for k,v in r[i].items(): ks[k]+=v
    print(n,'mean',{k:round(v/len(T),1) for k,v in ks.most_common(8)},'median total',S.median(sum(r[i].values()) for r in T))
print('median draw %.1f back %.1f yards %.0f stopped %.1f'%tuple(S.median(r[i] for r in T) for i in(0,6,3,4)))
