from common import *
def show(s,a,b,lim=70):
    p=[q for q,v in s['who'].items() if v=='Outlaw'][0]
    w=[r for r in s['D'] if r[1]==p and (r[6]) and a<=r[0]<b]
    print(s['name'],'white',len(w),'in',b-a,'s; tuples',[(r[0],r[2],str(r[3])[-6:],r[4],r[7]) for r in w[:lim]])
    ts=sorted({round(r[0],2) for r in w}); print('distinct times',len(ts))
for s in refs():
    if s['level']==24: show(s,40,60)
for s in ours():
    if s['name'] in('uc','ud'):
        a=crowd(s)[2][0][0]; show(s,a+14,a+34,40)
