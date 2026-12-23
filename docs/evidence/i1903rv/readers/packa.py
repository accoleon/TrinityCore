"""packa.py: the first causeway pack (Grizzled Warbringer, Beasttamer, Saberfang, two Totemcallers), the same creatures on both sides: seconds, party rate, per member, majors and the lust in it"""
import collections as C,json
from gap import S,tot
CD={'Arms':{107574:'Avatar',167105:'ColSmash',446035:'Bladest',227847:'Bladest'},'Elemental':{114050:'Asc',191634:'SK',443454:'AncSw',32182:'LUST'},'Subtlety':{121471:'Blades',280719:'SecTech',185313:'Dance',426591:'Goremaw'},'Blood':{49028:'DRW'},'Holy':{31884:'Wings',216331:'Crusader'}}
SP=('Blood','Holy','Arms','Elemental','Subtlety')
def packA(s):
    T=tot(s); b2=[b for b in s.boss if any(x for x in [1])]
    sent=[max(x[0] for x in s.s['d'] if x[6]==244100)]
    g=sorted((s.life[c][0],c) for c in s.kill if s.ent[c] in(245146,245143,245145,245190,245139) and s.life[c][0]>sent[0]-60)
    return g
if __name__=='__main__':
    for k in ['26968381','22980036']+[k for k in S if k[2:3] in 'ab']:
        s=S[k]; g=packA(s); g=g[:5]
        if len(g)<5: continue
        a=g[1][0]; ids={c for _,c in g}; z=max(s.kill[c] for c in ids)
        W=C.Counter(); tot5=0
        n=C.defaultdict(C.Counter)
        for x in s.s['d']:
            if a<=x[0]<=z and x[5] in ids:
                W[x[1]]+=x[3]; n[x[1]][int((x[0]-a)//15)]+=x[3]
        cd={q:[CD[q][x]+'@%d'%(t-a) for t,x in s.s['c'].get(q,()) if x in CD[q] and a-6<=t<=z and CD[q][x] not in('SecTech','AncSw','SK')] for q in SP}
        print('%s %s-%s %s first at %.0f, second +%.0f, dead +%.0f s, %.2f M/s |'%(k,'',s.s['lv'],[str(s.ent[c])[3:] for _,c in g],g[0][0],a-g[0][0],z-a,sum(W.values())/(z-a)/1e6),' '.join('%s %.2f'%(q[:4],W[q]/(z-a)/1e6) for q in SP),'| by 15 s',[round(sum(n[q][i] for q in SP)/15e6,1) for i in range(int((z-a)//15)+1)],{q:v for q,v in cd.items() if v},'dead',[(q,round(x-a)) for q,x,y in s.s['dead'] if x<z and y>a])
