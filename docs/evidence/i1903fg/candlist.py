import pickle,sqlite3,collections,csv,sys
from cand import FAM
name,opt,cls,eff,src,scr,seen,rais=pickle.load(open('/tmp/fg/data.pkl','rb'))
P={int(r['SpellId']):r for r in csv.DictReader(open('/tmp/fg/proc.tsv'),delimiter='\t')}
S=collections.defaultdict(list)
for l in open('/tmp/fg/scr.tsv').read().splitlines()[1:]:
    a,b=l.split('\t'); S[abs(int(a))].append(b)
db=sqlite3.connect('/tmp/fg/ev.sqlite')
def retail(s):
    """stack walk per (code,fight,target)"""
    st={};last={};c=collections.Counter()
    ev=db.execute("select code,fight,tgt,t,type,stack,src from e where abil=? and type like '%buff%' order by code,fight,tgt,t",(s,)).fetchall()
    for code,f,tg,t,ty,k,sr in ev:
        key=(code,f,tg)
        if ty=='applybuff': st[key]=1
        elif ty=='applybuffstack': st[key]=k or 2
        elif ty=='removebuffstack':
            c['rs']+=1
            if key in st and st[key]-(k or 0)>1: c['rs_multi']+=1
            st[key]=k or 0
            c['rs_cast']+=bool(db.execute("select 1 from e where code=? and fight=? and src=? and type='cast' and t between ? and ? limit 1",(code,f,sr,t-60,t+20)).fetchone())
        elif ty=='removebuff':
            n=st.pop(key,None)
            if n is None: c['r?']+=1
            elif n>=2:
                c['r_from2+']+=1
                c['r2_cast']+=bool(db.execute("select 1 from e where code=? and fight=? and src=? and type='cast' and t between ? and ? limit 1",(code,f,sr,t-60,t+20)).fetchone())
            else: c['r_from1']+=1
        if ty.startswith('apply'): c['max']=max(c['max'],k or 1)
    return dict(c)
def procs(s):
    r=P.get(s) or P.get(-s)
    if not r: return None
    return 'attr %s ch %s fam %s mask %s/%s/%s/%s pf %s/%s ph %s'%(r['AttributesMask'],r['Charges'],r['SpellFamilyName'],*[r['SpellFamilyMask%d'%i] for i in range(4)],r['ProcFlags'],r['ProcFlags2'],r['SpellPhaseMask'])
A=[];B=[]
for s in set(opt)|set(P)|{-x for x in P if x<0}:
    ch,cu,pf,pc,ppm=opt.get(s,(0,0,0,0,0)); fam=cls.get(s,(0,))[0]
    r=P.get(s) or P.get(-s); 
    tch=int(r['Charges']) if r and int(r['Charges']) else ch
    ra=rais.get(s,[])
    if fam not in FAM and s not in src and s not in seen: continue
    at=int(r['AttributesMask']) if r else 0
    reach=s in src or s in scr or s in seen
    if tch and (cu>1 or any(v>0 for _,v in ra)): A.append((s,fam,ch,cu,ra,at,reach,tch))
    if at&16: B.append((s,fam,ch,cu,ra,at,reach,tch))
def show(L):
    for s,fam,ch,cu,ra,at,reach,tch in sorted(L,key=lambda x:(not x[6],x[1],x[0])):
        print(s,name.get(s),FAM.get(fam,fam),'ch%d/%d cum%d'%(ch,tch,cu),'raise',[(t,name.get(t),v,sorted(src.get(t,['-']))[0]) for t,v in ra],'ROW',procs(s),'SCR',S.get(s),'SRC',sorted(src.get(s,['-']))[:2],'inscr',s in scr,'LOG',retail(s) if s in seen else None,'AURAS',[(e[2],e[4]) for e in eff.get(s,[])],sep=' | ')
if __name__=='__main__':
    print('## A charges and stack',len(A)); show(A); print('\n## B attr16 rows',len(B)); show([b for b in B if b not in A])
