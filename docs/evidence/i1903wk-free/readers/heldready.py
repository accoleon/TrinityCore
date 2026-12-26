"""heldready.py SET...: every member off the tank that a tomb still held within Pulverize as it landed: its own casts that end the root and whether each stood ready
(the cooldown rows: last cast and its length; Forbearance for Divine Shield), and every immunity a root order spent: seconds before the landing, how the others were held."""
import sys,sqlite3,json
from ev import *
from pair import pairs
OWN={261:{31224:'Cloak of Shadows',1856:'Vanish'},65:{642:'Divine Shield'},71:{227847:'Bladestorm',446035:'Bladestorm'},262:{58875:'Spirit Walk'},250:{}}
tot=bad=0
for d in sys.argv[1:]:
    c=sqlite3.connect(f'file:{base.W}{d}/{d}.sqlite?mode=ro',uri=True)
    for S in base.keys(d):
        for w,ms,b,land,A in pairs(S):
            for g,m in S['members'].items():
                if g==S['tank']: continue
                e=[x for x in S['ev'] if x[1]==g and x[3]=='hazard' and x[4].get('what') in('root_held','root_ended') and w-4<=x[0]<=land+5]
                for x in S['ev']:
                    if x[1]==g and x[3]=='root_free' and w-4<=x[0]<=land and x[4]['spell'] in(31224,1856,642): print('  spent',d+S['label'],round(land),m[0],x[4]['name'],'%.1f s before the landing'%(land-x[0]),'still held' if x[4]['still_held'] else 'free','hit' if any(r[4]==1240280 and r[1]==g and abs(r[0]-land)<1 for r in S['taken']) else 'not hit')
                h=[x for x in e if x[0]<=land-.05]
                if not h or h[-1][4]['what']!='root_held': continue
                hit=[r for r in S['taken'] if r[4]==1240280 and r[1]==g and abs(r[0]-land)<1]
                if not hit: continue
                tot+=1;last={}
                for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and feature='cooldown' and type='cast'",(S['run'],g)):
                    p=json.loads(p);t=(t-S['start'])/1000
                    if t<=land and p['spell'] in OWN.get(m[1],{}): last[p['spell']]=t+p['cooldown_ms']/1000
                # a cast the cooldown rows do not name: its use as a root ender, on a walk, or by its aura; the length is the shortest gap between two uses of the archive or the base value
                BASE={58875:60,1856:120,31224:120,642:300,227847:90}
                used=[(x[0],x[4]['spell']) for x in S['ev'] if x[1]==g and x[3] in('root_free','move_ability') and x[4].get('cast_result')==0 and x[4].get('spell') in BASE]
                used+=[(a[0],a[2]) for a in S['aura'] if a[1]==g and a[3]==0 and a[2] in BASE]
                for t,s in used:
                    if t<=land and s in OWN.get(m[1],{}): last[s]=max(last.get(s,-1),t+BASE[s])
                fb=[a for a in S['aura'] if a[1]==g and a[2]==25771 and a[0]<land]
                R=[n for s,n in OWN.get(m[1],{}).items() if last.get(s,-1)<=land-2.6 and not(s==642 and fb and fb[-1][3]!=2) and not(s==446035)]
                bad+=bool(R);print('HELD AND HIT',d+S['label'],round(land),m[0],m[1],'ready:',R or 'nothing','back in',{OWN[m[1]][s]:round(t-land) for s,t in last.items() if t>land},'root','%.1f'%(land-h[-1][0]),'s','dead' if any(a==g and land-1<t<land+8 for t,a in S['dead']) else '')
print('held and hit',tot,'with an own cast ready',bad)
