"""Cryo Surge as the debuff it is (1239860, one bearer, a burst round it each second): each one from its dispel events, with what ended it, its seconds, and who was struck by it."""
import base,json,sys,collections as C
def surges(S):
    on={};out=[]
    for e in S['ev']:
        p=e[4]
        if e[2]!='dispel': continue
        sp=p.get('spell') if e[3]!='cast' else None
        if e[3]=='applied' and 1239860 in (p.get('spell'),p.get('aura'),p.get('aura_id')): out.append([e[0],None,e[1],p,None])
        if e[3]=='ended' and 1239860 in (p.get('spell'),p.get('aura'),p.get('aura_id')):
            for x in out:
                if x[1] is None and x[2]==e[1]: x[1]=e[0];x[4]=p
    return out
if __name__=='__main__':
    S=[x for x in base.keys('sp') if x['label']=='pi'][0]
    for t in('applied','ended','cast'):
        print(t,json.dumps(next(e[4] for e in S['ev'] if e[2]=='dispel' and e[3]==t)))
    for d in('sg','sp'):
        A=[(S,x) for S in base.keys(d) for x in surges(S) if S['from']<=x[0]<=S['to']];ln=[x[1]-x[0] for S,x in A if x[1]]
        print(d,'surges',len(A),'per key',round(len(A)/len(base.keys(d)),1),'seconds',[round(q,1) for q in sorted(ln)[::max(1,len(ln)//12)]],'over 4 s',sum(q>4 for q in ln),C.Counter(str(x[4].get('how') or x[4].get('result') or x[4].get('by')) for S,x in A if x[1] and x[1]-x[0]>4),'two at once',sum(any(y is not x and S2 is S and y[0]<(x[1] or 0) and (y[1] or 0)>x[0] for S2,y in A) for S,x in A))
        for S,x in A:
            if x[1] and x[1]-x[0]>4: print('  ',S['label'],round(x[0]-S['from']),S['members'][x[2]][1],round(x[1]-x[0],1),{k:v for k,v in x[4].items() if k in('how','result','by','reason','dispeller','ready','why','wait_ms','healer_cd_ms')},'dispels',[(round(e[0]-x[0],1),S['members'].get(e[1],'??')[1],e[4].get('result'),(e[4].get('removed') or e[4].get('aura_name') or e[4].get('name') or e[4].get('spell'))) for e in S['ev'] if e[2]=='dispel' and e[3]=='cast' and x[0]-8<=e[0]<=x[1]+.2][:5])
