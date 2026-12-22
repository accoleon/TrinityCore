"""The tank in the draw and the first 20 s of the stand: ours and the reference Brewmaster."""
from g import *
import pickle,collections as C,statistics as st
o=pickle.load(open('ref_taken.pkl','rb')); 
def summ(L,S):
    # rows (kind, hitflag, removed, absorbed, original)
    sw=[x for x in L if x[0]=='sw']; hit=[x for x in sw if x[1]]
    c=[x for x in L if x[0]=='cast']; s=[x for x in L if x[0]=='stag']
    k=1/max(S,1)/1e3
    return 'swings/s %.1f landed %.0f%% net %.0fk/s absorbed %.0fk/s | casts net %.0fk/s | stagger ticks %.0fk/s | lost %.0fk/s'%(len(sw)/max(S,1),100*len(hit)/max(1,len(sw)),sum(x[2] for x in sw)*k,sum(x[3] for x in sw)*k,sum(x[2] for x in c)*k,sum(x[2] for x in s)*k,sum(x[2] for x in L)*k)
def refrows(q,a,b,who):
    out=[]
    for t,e in q['taken']:
        if e.get('targetID')!=who or not a<=t<b or e['type']!='damage': continue
        ab=e['abilityGameID']; ht=e.get('hitType'); hp=e.get('hitPoints')
        kind='sw' if ab==1 else 'stag' if ab==124255 else 'cast'
        out.append((kind,ht in(1,2,4,5) and e.get('amount',0)+e.get('absorbed',0)>0,e.get('amount',0),e.get('absorbed',0),e.get('unmitigatedAmount',0),t,100*hp/e['maxHitPoints'] if hp is not None else None))
    return out
if __name__=='__main__':
    for x,q in o.items():
        rl=q['pl'][q['tk']]['spec']; stand=9.0
        for nm,a,b in (('0-9 s',0,9),('9-29 s',9,29)):
            r=refrows(q,a,b,q['tk']); hp=[z[6] for z in r if z[6] is not None]
            print(x,rl,nm,summ(r,b-a),'hp min %.0f'%min(hp) if hp else '')
    A=[];B=[]
    for q in gathers(1):
        R=q['R'];tk=q['tank'];t0=q['t0']
        L=[(t,('sw' if d['kind']=='melee' else 'stag' if d['spell']==124255 else 'cast',d['damage']+d['absorbed']+d['staggered']>0,d['health_removed'],d['absorbed'],d['original'],t,100*d['hp']/d['max_hp'])) for t,g,k,xx,y,d in R if k=='damage.taken' and g==tk and t>=t0]
        first=min(t for t,g,k,xx,y,d in R if k=='pull.engaged' and t>=t0-1)
        s0=[t for t,g,k,xx,y,d in R if k=='pull.chain' and d['result']=='stand' and t>=t0]; reg=[t for t,g,k,xx,y,d in R if k=='pull.chain' and d['result']=='regroup' and t>=t0][0]
        s0=s0[0] if s0 and s0[0]<reg+20 else None
        fd=q['deaths'][0][0] if q['deaths'] else 1e9
        e=min(reg+4+20,fd) if s0 is None else min(s0+20,fd)
        S=s0 or reg+4
        a=[z for t,z in L if first<=t<S]; b=[z for t,z in L if S<=t<e]
        print(q['run'],q['party'],'draw %.0f s'%(S-first),'clock' if s0 else 'NEVER',summ(a,S-first),'hp min %.0f'%min([z[6] for z in a]+[100]),'\n     stand',summ(b,e-S),'hp0 %.0f'%([z[6] for z in a]+[100])[-1 if a else 0],'min %.0f'%min([z[6] for z in b]+[100]))
