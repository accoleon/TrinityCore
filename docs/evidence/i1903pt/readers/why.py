from plib import *
# dealers more than 25 yd from the tank as a stand begins: what they did in the 12 s before
W=C.defaultdict(list)
q="select t,guid,feature,type,payload from event where run_id=3 and ((feature='shelter' and type in('target','arrive','hold')) or (feature='owner' and type='claim') or (feature='controller' and type='order' and payload like '%pull_chain%') or (feature='recovery') or (feature='boon')) order by t"
for t,g,f,ty,p in db.execute(q): W[g].append((t,f,ty,p))
tot=C.Counter()
for k,P in sorted(PR.items()):
    prev=None
    for r in P['sp']:
        first=r[2] and not(prev and prev[2] and r[0]-prev[0]<3000);prev=r
        if not first or len(r[7])<8: continue
        for s in('Rogue-Subtlety','Warrior-Arms'):
            m=P['m'][s];p=pos(m,r[0],1500)
            if not p or d2(*p,r[4],r[5])<=25: continue
            ev=[e for e in W[m['g']] if r[0]-12000<=e[0]<=r[0]]
            tags=C.Counter()
            for t,f,ty,pl in ev:
                j=json.loads(pl)
                if f=='shelter': tags['shelter']+=1
                elif f=='owner': tags['own:'+j['owner']]+=1
                elif f=='controller' and j.get('step')=='wait' : tags['waitorder']+=1
                else: tags[f+'.'+ty if f!='controller' else 'x']+=1
            wo=[json.loads(pl) for t,f,ty,pl in W[m['g']] if f=='controller' and '"step":"wait"' in pl and r[0]-25000<t<=r[0]]
            ws='%.0f'%d2(wo[-1]['spot_x'],wo[-1]['spot_y'],r[4],r[5]) if wo else '-'
            trk=[pos(m,r[0]-dt*1000,1200) for dt in(12,8,4,0)]
            tk=[pos(P['m']['DeathKnight-Blood'],r[0]-dt*1000,1200) for dt in(12,8,4,0)]
            yd=['%.0f'%d2(*a,*b) if a and b else '-' for a,b in zip(trk,tk)]
            mv=sum(d2(*a,*b) for a,b in zip(trk,trk[1:]) if a and b)
            tm=sum(d2(*a,*b) for a,b in zip(tk,tk[1:]) if a and b)
            print(k,int(r[0]),'ch',r[8],s[:3],'yd to tank -12/-8/-4/0',yd,'walked %.0f tank %.0f'%(mv,tm),'wait point to tank',ws,dict(tags),r[3])
