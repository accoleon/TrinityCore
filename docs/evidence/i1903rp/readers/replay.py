"""The new rules over our recorded draws: which tags stay a taunt or pull, what the run speed gives, whether the ground strike and Vampiric Blood are ready before the stand."""
import pickle,math
from collections import Counter,defaultdict
from norm import at
G=[g for g in pickle.load(open('gathers.pkl','rb')) if g['side']=='ours' and g['stand'] and g['stand']-g['contact']>=5]
q=lambda x,p=.5:round(sorted(x)[min(len(x)-1,int(len(x)*p))],2) if x else None
T=Counter(); names=defaultdict(Counter); later=Counter(); n=0
for g in G:
    for t,d in g['rows']:
        if d.get('result')!='draw' or d.get('cast_result') or not g['contact']-1.5<=t<g['stand']: continue
        s={49576:'Grip',56222:'Command'}.get(d['spell'],d['spell']); T[s]+=1; names[s][d['name'],d['entry']]+=1
        # a creature on a member within the next 8 s while this tool is still away
        b=any(t<tt<=t+8 and tt<g['stand'] and sp.get('fighting',0)>sp.get('on_tank',0) for tt,sp in g['sp'])
        later[s,'creature loose within 8 s' if b else 'none loose']+=1
print('draws by tool',dict(T)); print({k:v.most_common(8) for k,v in names.items()}); print(dict(later))
# the speed
R=100*0; W=[];N=[]
for g in G:
    a=0;b=0;t=g['contact']
    while t<g['stand']-.25:
        p,r=at(g['track'],t),at(g['track'],t+.25)
        if p and r:
            v=math.dist(p,r)/.25; a+=.25
            # running at a steady or sped-up rate: the rating's 13.4 points on the rate it ran at
            b+=.25/( (v/7+.134)/(v/7) ) if 6.5<=v<=12 else .25
        t+=.25
    W.append(a);N.append(b)
print('draw s now',q(W),'mean',round(sum(W)/len(W),2),'with the rating',q(N),'mean',round(sum(N)/len(N),2),'gives',round((sum(W)-sum(N))/len(W),2),'s a gather')
# readiness 3 s before the stand, party stands and all
for s,nm,cd in((43265,'Death and Decay',15),(55233,'Vampiric Blood',30)):
    c=Counter()
    for g in G:
        k=g.get('kind') or next((d.get('stand_kind') for t,d in g['rows'] if d.get('stand_kind')),None)
        prev=[x[0] for x in g['casts'] if x[1]==s and x[0]<g['stand']-3]
        r='ready' if not prev or g['stand']-3-prev[-1]>=cd else 'away'
        ahead=any(x[1]==s and g['stand']-3<=x[0]<g['stand'] for x in g['casts']); after=any(x[1]==s and g['stand']<=x[0]<g['stand']+5 for x in g['casts'])
        c[r,'cast ahead' if ahead else 'cast in the first 5 s' if after else 'neither']+=1
    print(nm,'3 s before the stand:',dict(c))
