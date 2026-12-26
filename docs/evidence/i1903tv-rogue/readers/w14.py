"""w14.py NAME=DB...: the Rogue from the moment the first large window (14) of the ridge opens: M in 20 s, creatures alive and within 10 yd of her and of the tank (mean of seconds 1 to 12), when Shadow Dance and
Secret Technique went out after they were due, what held them; the same from the first blow on the Avatar of Determination."""
from geo import *
for a in sys.argv[1:]:
    nm_,p=a.split('=');d=sqlite3.connect(f'file:{p}?mode=ro',uri=True);rn=d.execute('select max(run_id) from keystone_run').fetchone()[0];E={e for (e,) in d.execute("select entry from unit where name='Avatar of Determination'")}
    A=[];B=[];late=[]
    for S in oload(p):
        dm=lambda t:sum(x[5] for x in S['dmg'] if x[1]==S['g'] and 0<=x[0]-t<20)/1e6
        w=next(((t,q) for t,q in S['win'] if q['window']==14 and q['result']=='opened'),None);av=next((x[0] for x in S['dmg'] if x[3] in E),None)
        if av is None: continue
        if av<460 and len(S['mem'])==5 and next((x[0] for x in S['dmg'] if x[3]==241812),None) is None:
            T_=[x for x in table(S,av,None,(d,rn,None))[1:] if x];B.append((dm(av),st.mean(x[1] for x in T_) if T_ else 0,st.mean(x[2] for x in T_) if T_ else 0))
        else: continue
        if not w: print(nm_,S['run'],'window 14 did not open; Avatar first struck %.0f, Rogue 20 s from there %.1f M'%(av,B[-1][0]));continue
        t=w[0];T_=[x for x in table(S,t,None,(d,rn,None))[1:] if x];m=[st.mean(x[i] for x in T_) for i in(0,1,2)] if T_ else [0]*3
        s=[(q.get('spell_name'),q['state'],q['late_ms'],q['held']) for q in {q['order_id']:q for tt,f,ty,q in S['ev'] if ty=='order' and q.get('kind')=='burst' and q.get('window')==14}.values()]
        late+=[x[2] for x in s if x[1] in('fired','landed')]
        A.append((dm(t),*m));print(nm_,S['run'],'window 14 at %.0f, Avatar %.0f; pack %s/%s | Rogue %.1f M in 20 s | alive %.1f, at her %.1f, at the tank %.1f |'%(t,av,w[1].get('at_tank'),w[1].get('fighting'),dm(t),*m),s,'| from the Avatar %.1f M'%B[-1][0])
    print('##',nm_,'window 14 opened',len(A),'median M %.1f, alive %.1f, at her %.1f, at the tank %.1f'%tuple(st.median(x[i] for x in A) for i in range(4)),'| presses fired, ms after due: median',st.median(late) if late else None,'of',len(late),'| from the Avatar, n',len(B),'median M %.1f, at her %.1f, at the tank %.1f'%tuple(st.median(x[i] for x in B) for i in range(3)))
