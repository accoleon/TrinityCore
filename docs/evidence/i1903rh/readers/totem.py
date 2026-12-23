import pickle
from plan import *
X=pickle.load(open('norm.pkl','rb'))
from norm import bell
for q in X:
    if q['src']=='log':
        print(q['id'],'totem',[round(c['t'],1) for c in q['cast'] if c['s']==383013],'cures',[(round(d[0],1),d[3]) for d in q['D'] if d[2]==383015],'mana',)
    else:
        o=[(round(t,1),d['state'],d['reason'],role(d['target']),round(d.get('loss_pct',0))) for t,n,fe,ty,d in q['raw']['ev'] if (fe,ty)==('controller','order') and d.get('spell')==383013 and d['state'] not in('accepted',)]
        o2=[(round(t,1),ty) for t,n,fe,ty,d in q['raw']['ev'] if fe in('rotation','cooldown') and d.get('spell')==383013]
        cu=[(round(t,1),role(d['target']),d['result'],d['spell']) for t,n,fe,ty,d in q['raw']['ev'] if (fe,ty)==('dispel','cast') and d['spell'] not in(4987,20594)]
        en=[(round(t,1),role(d['target'])) for t,n,fe,ty,d in q['raw']['ev'] if (fe,ty)==('dispel','ended') and d['why']=='dispel' and d['aura']==1234846 and not any(abs(t-x[0])<.3 and x[3]==role(d['target']) for x in q['D'])]
        print(q['id'],[round(b) for b in bell(q)],'\n   ord',o,'\n   cast',o2,'\n   cures',cu,en)
