"""Whom the damage dealers strike with their direct single-target abilities, seconds from the tank's stand: shares of blows by creature."""
import base,sec,mark,json,sys,collections as C
ST={12294,260798,1464,7384,1269383,445579, 188389,285452,  196819,185438,8676,53,1856,200758,319175,280719,426591,   49998,206930,195182, 275773,25912,1241413,53600, 1}
L=json.load(open(base.W+'logs.json'))
def rows(S,lim):
    m=mark.marks(S);
    if not m: return
    o=S['from']+m['stand'];A=C.defaultdict(C.Counter)
    al=sec.series(S);seen={}
    for r in sorted(S['dealt'],key=lambda r:r[0]):
        s=r[0]-o
        if not -3<=s<lim or r[4] not in ST or r[4]==1 or not r[5]: continue
        k=(r[1],r[4]);
        if r[0]-seen.get(k,-9)<.3: continue   # the first target of a blow
        seen[k]=r[0];n=str(S['unit'].get(r[2],(0,'?'))[1]);sp=str(S['members'][r[1]][1])
        A[sp][(int(max(0,s)//10),n)]+=1
    return A
def main():
    G=[('blood logs',[base.log('22980036'),base.log('26968381')]),('other logs',[base.log(r) for r in L if r not in('22980036','26968381','23320902','27648502','22537757')])]+[(d,[S for S in base.keys(d) if not any(t<=S['to'] for t,g in S['dead'])]) for d in sys.argv[1:] or('sg','sp')]
    for k,SS in G:
        T=C.Counter();Q=C.defaultdict(C.Counter)
        for S in SS:
            m=mark.marks(S);A=rows(S,(m['under3'] or 80)-m['stand']) or {}
            for sp,c in A.items():
                for (b,n),v in c.items():
                    if any(w in n for w in('Avatar','Rumbler','Mauler','Revenant','Frostfang','Squall','Tomb')): Q[sp if k!='other logs' else 'all'][n.split()[-1]]+=v
        print(k,len(SS))
        for sp,c in Q.items():
            t=sum(c.values());print('   ',sp,t,{n:round(v/t,2) for n,v in c.most_common()})
main()
