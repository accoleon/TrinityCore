"""final.py SEEDS: before and after in the replay; 'recorded builds' = the rows of i1903dj with its amounts (no Healing Tide heal, no critical Earth Shield and Earthliving, Healing Rain without Earth Shield)"""
import ev,sys
A=('/tmp/fs/264_dj.dsl','role',{'F':False}); B=('/tmp/fs/264_base.dsl','role',{}); C=('/tmp/fs/264_ns.dsl','role',{})
if __name__=='__main__':
    n=int(sys.argv[1]); r=ev.table([A,B,C],loads=(200,300,400,500),seeds=n)
    print('the same fights with and without the change: a member dies only before / only after')
    k=lambda v,l: r[v[0],v[1],str(v[2]),l]
    for l in(300,400,500):
        b,c=k(B,l),k(C,l); print(l,sum(bool(x[5]) and not y[5] for x,y in zip(b,c)),'/',sum(bool(y[5]) and not x[5] for x,y in zip(b,c)),'of',len(b))
