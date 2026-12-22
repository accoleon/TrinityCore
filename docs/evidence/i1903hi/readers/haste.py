"""Haste read from Rip's tick spacing (1.6 s with Circle of Life and Death), attack power and Bloodlust round the first stand."""
import pickle,collections as C,statistics as st
from tl import N,ST
def h(D,a,b):
    tt=C.defaultdict(list)
    for d in D:
        if a-1<=d[0]<b: tt[d[1]].append(d[0])
    g=[y-x for v in tt.values() for x,y in zip(v,v[1:]) if .5<y-x<2.2]
    return '%.2f'%(1.6/st.median(g)) if len(g)>2 else ' -  '
B=[(i,i+5) for i in range(0,40,5)]
R=pickle.load(open('refa.pkl','rb'))['26582959']; t0=31
P=pickle.load(open('ez.pkl','rb'));L=P[("Rq8vjW6TXLaMwYPA",1,2)]
print('ref  haste',*(h([(d[0]-t0,d[3]) for d in R['damage'] if d[1]==2 and d[2]==1079 and d[5]],*b) for b in B))
ap=[((e['timestamp']-7389)/1000-t0,e.get('attackPower')) for e in L if e.get('attackPower') and e.get('sourceID')==2 and e['type']=='cast']
print('ref  AP   ',*(int(st.median([a for t,a in ap if x<=t<y] or [0])) for x,y in B),'Bloodlust +3.3')
for k in pickle.load(open('our3.pkl','rb')).values():
    g=[g for g,s in k['members'].items() if s=='Feral'][0]; t0=ST.get(k['name'],35); nm=k['name']
    D=[(r[0]-t0,r[5]['target_guid']) for r in k['rows'] if r[1]==g and r[2]=='damage.done' and r[5]['spell']==1079 and r[5]['kind']=='periodic']
    ap=[(r[0]-t0,r[5]['ap']) for r in k['rows'] if r[1]==g and r[2]=='damage.white']
    bl=[round(r[0]-t0,1) for r in k['rows'] if r[1]==g and r[2]=='metrics.aura' and r[5]['spell']==2825 and r[5]['what']=='apply' and -20<r[0]-t0<60]
    print(nm,'haste',*(h(D,*b) for b in B)); print(nm,'AP   ',*(int(st.median([a for t,a in ap if x<=t<y] or [0])) for x,y in B),'Bloodlust',bl)
