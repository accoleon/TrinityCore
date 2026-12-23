import pickle,collections,statistics as st
X=pickle.load(open('norm.pkl','rb'))
from norm import bell,SP,TH
def fold(q):
    """aura spells per member: (m,start,end,why/dispeller,stack list[(t,n)],ticks)"""
    out=[]
    for m in('Blood','Holy','Elem','Arms','Subt'):
        cur=None
        for t,mm,n,ty in sorted(q['A'],key=lambda x:x[0]):
            if mm!=m: continue
            if n==0:
                if cur: cur['e']=t; cur['why']=ty; out.append(cur); cur=None
            elif cur is None or ty=='applydebuff': 
                if cur: cur['e']=t; out.append(cur)
                cur=dict(m=m,s=t,e=q['len'],why='end',st=[(t,n)])
            else: cur['st'].append((t,n))
        if cur: out.append(cur)
    for c in out:
        c['ticks']=[e for e in q['taken'] if e['s']==SP and e['m']==c['m'] and c['s']-.05<=e['t']<=c['e']+.05]
        c['disp']=next((d for d in q['D'] if d[3]==c['m'] and abs(d[0]-c['e'])<.3),None)
    return sorted(out,key=lambda c:c['s'])
if __name__=='__main__':
    for q in X:
        F=fold(q); mx=q['mx']; L=q['len']/60
        per=collections.defaultdict(float)
        for c in F: per[c['m']]+=sum((e['dmg']+e['ab']+e['over']) for e in c['ticks'])/mx.get(c['m'],1e6)*100
        tot4=sum(v for k,v in per.items() if k!='Blood')
        print(f"{q['id']:9} {q['len']:4.0f}s apps/min {len(F)/L:4.1f} bearsec/min {sum(c['e']-c['s'] for c in F)/L:5.1f} ticks/min {sum(len(c['ticks']) for c in F)/L:4.1f} dur med {st.median(c['e']-c['s'] for c in F):.1f} | %/min tank {per['Blood']/L:4.0f} four {tot4/L:4.0f} | apps "+' '.join(f"{m[:2]}{sum(c['m']==m for c in F)}" for m in('Blood','Holy','Elem','Arms','Subt'))+" | end "+str(dict(collections.Counter((c['disp'][1],c['disp'][2]) if c['disp'] else c['why'] for c in F))))
