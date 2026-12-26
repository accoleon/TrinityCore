"""Each dispel order a graver need ended before its cast (`reason` other_order): whom it was for, whom the healer cured instead and when, the health of both then, and the deaths of the two
in the next 15 s; then each healer's death while it carried Cryo Surge 1239860 and its last dispel before. yields.py DB..."""
import sys;from sides import *
def hp(S,g,t):
    v=[x for x in S['pos'].get(g,[]) if x[0]<=t];return round(100*v[-1][3]/max(1,v[-1][4])) if v else None
for d in sys.argv[1:]:
    for S in keys(d,force=False):
        M=S['members'];O=[e for e in S['ev'] if (e[2],e[3])==('controller','order') and e[4]['kind']=='dispel']
        for t,g,f,ty,p in O:
            if p['state']=='cancelled' and p['reason']=='other_order':
                n=next((e for e in O if e[0]>=t-.1 and e[1]==g and e[4]['state']=='issued' and e[4]['order_id']>p['order_id']),None);l=n and next((e for e in O if e[4]['order_id']==n[4]['order_id'] and e[4]['state']=='landed'),None)
                back=next((e for e in O if e[4]['state']=='landed' and e[0]>=t and e[4]['target_guid']==p['target_guid'] and e[4]['aura']==p['aura']),None)
                two=[p['target_guid']]+([n[4]['target_guid']] if n else [])
                print(d,S['label'],round(t,1),'aura',p['aura'],'from',M[p['target_guid']][0],f"loss {p['loss_pct']:.0f} hp {hp(S,p['target_guid'],t)}",'to',n and M[n[4]['target_guid']][0],n and f"loss {n[4]['loss_pct']:.0f} hp {hp(S,n[4]['target_guid'],t)}",'landed after',l and round(l[0]-t,2),'| the first cured after',back and round(back[0]-t,1),'| deaths',[(round(q-t,1),M[g2][0]) for q,g2 in S['dead'] if 0<=q-t<15 and g2 in two])
        h=S['healer'];ap=[e for e in S['ev'] if e[2]=='dispel' and e[1]==h and e[4].get('aura')==1239860]
        for t,g in S['dead']:
            if g!=h: continue
            a=[e for e in ap if e[0]<t and e[3]=='applied'];z=[e for e in ap if e[0]<t-.05 and e[3]=='ended']
            if a and (not z or z[-1][0]<a[-1][0]) and t-a[-1][0]<10.5:
                c=[e for e in S['ev'] if (e[2],e[3])==('dispel','cast') and e[4].get('dispeller_guid')==h and e[0]<=t]
                print('HEALER DEATH WITH CRYO SURGE',d,S['label'],round(t,1),'put',round(a[-1][0],1),'last dispels',[(round(e[0],1),e[4]['target']) for e in c[-2:]])
