"""hazard.py: deaths against the loss that was measured, not projected: over 5 s windows the square of what a member lost beyond its healing over its pool (floored at half), per set."""
import collections as C, replay as R
def stat(f):
    n=int(f['fight_s'] if f['src']=='ref' else f['o']['fight_s']); first=min([d[0] for d in f['deaths'] if d[0]>=0]+[1e9]); out=C.Counter()
    for m,(lost,heal,mx) in f['by'].items():
        mx=mx or (1.6e6 if m[0]=='t' else 1.05e6); pool=mx
        for i in range(0,n-4,5):
            if i>first: break
            l=sum(lost[i:i+5]); h=sum(heal[i:i+5]); x=max(0,l-h)/5; eff=max(pool,.5*mx); out[m[0]=='t']+=5*(x/eff)**2; pool=max(0,min(mx,pool+h-l))
    return out
if __name__=='__main__':
    S=C.defaultdict(C.Counter)
    for f in R.F:
        if not R.judged(f) or 'by' not in f: continue
        s=stat(f); k=(f['src'],f['spec'],f['level']); S[k]['n']+=1; S[k]['t']+=s[True]; S[k]['o']+=s[False]
        d=[d for d in f['deaths'] if 0<=d[0]<=(f['fight_s'] if f['src']=='ref' else f['o']['fight_s'])+1]
        if d: S[k]['dt' if d[0][1]=='t' else 'do']+=1
    for k,v in sorted(S.items(),key=str): print(*k,'| gathers',v['n'],'| tank first deaths',v['dt'],'square %.2f'%v['t'],'| others',v['do'],'square %.2f'%v['o'],'deaths over it %.1f'%(v['do']/max(1e-9,v['o'])))
