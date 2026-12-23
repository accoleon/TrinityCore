"""draw.py: a gather from its first creature fighting to its stand and after: how many creatures fight, how far the ones off the stack are and what they do; the creatures dead before the stand; the dealers' first strikes."""
import sys, json, collections as C, statistics as S, mj
def go(ps):
    far=C.Counter(); near=0; tot=0; early=C.defaultdict(list); tdraw=C.defaultdict(list)
    for d in ps:
        for P in mj.load(d):
            dec=[(e[0],e[4]) for e in P['ev'] if e[2]=='pull' and e[3]=='capacity' and e[4]['result']=='decide' and e[0]<2500 and e[4]['chosen']>=5]
            sp=[(e[0],e[4]) for e in P['ev'] if e[2]=='pull' and e[3]=='stand_pack' and e[0]<2500]
            dmg=C.defaultdict(list); 
            for e in P['ev']:
                if e[2]=='damage' and e[3]=='done' and e[4].get('target_entry'): dmg[int(e[0])].append((mj.role(P['mem'][e[1]]),e[4]['amount'],e[4]['target_guid'],e[4].get('killed')))
            for i,(t,p) in enumerate(dec):
                end=dec[i+1][0] if i+1<len(dec) else t+200; st=next((x for x,q in sp if x>=t and q.get('stand') and q['chain']==p['chain'] and x<end),None); first=next((x for x,q in sp if x>=t and x<end and q['fighting']),None)
                if st is None or first is None: continue
                dd=sum(a for s in range(int(first),int(st)) for r,a,g,k in dmg[s] if r=='dealer'); dead={g for s in range(int(first),int(st)) for r,a,g,k in dmg[s] if k}; al=sum(a for s in range(int(first),int(st)+90) for r,a,g,k in dmg[s] if r=='dealer')
                early[P['lv']].append((len(dead),dd/max(1,al))); tdraw[P['lv']].append((st-first,p['proj_draw_s'],p['chosen'],p['beside']))
                for x,q in sp:
                    if st<=x<min(end,st+25) and q['chain']==p['chain']:
                        tot+=q['fighting']; near+=q['near']
                        for w in (q.get('far') or '').split(';'):
                            a=w.split(':')
                            if len(a)<6: continue
                            far[P['lv'],'cast' if a[2]!='0' else 'moving' if a[4]=='moving' else 'still', 'on the tank' if a[3]=='tank' else 'on a member', 'over 25 yd' if int(a[1])>25 else '8 to 25 yd', a[0] if a[4]!='moving' else '']+=1
    print('from the stand, 25 s: creature-seconds fighting',tot,'at the tank',near,'%.0f %%'%(100*near/max(1,tot)))
    for k,v in far.most_common(22): print(v,*k)
    for lv in early: print('+%d'%lv,len(early[lv]),'gathers; dead before the stand: mean %.2f; dealers damage before the stand: median %.0f %% of the first 90 s'%(S.mean(x[0] for x in early[lv]),100*S.median(x[1] for x in early[lv])),'| draw seconds median %.0f, projected %.0f'%(S.median(x[0] for x in tdraw[lv]),S.median(x[1] for x in tdraw[lv])),[ (round(a),c,b) for a,_,c,b in tdraw[lv]][:30])
go(sys.argv[1:])
