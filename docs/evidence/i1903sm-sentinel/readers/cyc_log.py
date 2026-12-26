"""cyc_log.py [-c]: per Shattering Frostspike (its cast's end is second 0) of every stored log: the boss, the tank, each Fractured Shivercore, the soak of
each Rimeshatter circle; -c adds every cast of the five players up to the second core's death"""
import sys,math,collections as C,bisect
from lg import load,RUNS
from gt_log import fight
MOVE={1953:'Blink',212653:'Shimmer',36554:'Shadowstep',2983:'Sprint',6544:'Heroic Leap',100:'Charge',190784:'Divine Steed',48265:"Death's Advance",58875:'Spirit Walk',192063:'Gust of Wind',2645:'Ghost Wolf',109132:'Roll',115008:'Chi Torpedo',111771:'Gateway',48020:'Demonic Circle',111400:'Burning Rush',195072:'Fel Rush',189110:'Infernal Strike',121536:'Angelic Feather',73325:'Leap of Faith',102401:'Wild Charge',252216:'Tiger Dash',1850:'Dash',106898:'Stampeding Roar',212552:'Wraith Walk',119996:'Transcendence',192077:'Wind Rush',781:'Disengage',190925:'Harpoon',195457:'Grappling Hook',370665:'Rescue',116841:"Tiger's Lust",331866:'x',444347:"Death Charge",3411:'Intervene'}
w=lambda e:(e['y']/100,-e['x']/100)
def nm(o,s):
    v=o['ab'].get(s,s); return v.get('name') if isinstance(v,dict) else v
def tracks(o,a,e):
    P=C.defaultdict(list); act=o['act']
    for k,evs in o['ev'].items():
        for x in evs:
            if 'x' in x and a-5<=x['s']<=e+2:
                who=(x['sourceID'],x.get('sourceInstance')) if x.get('resourceActor')==1 else (x['targetID'],x.get('targetInstance'))
                P[who].append((x['s'],*w(x),x.get('hitPoints'),x.get('facing')))
    for v in P.values(): v.sort()
    return P
def at(tr,s,lim=3):
    if not tr: return None
    i=bisect.bisect(tr,(s,)); c=[tr[j] for j in(i-1,i) if 0<=j<len(tr)]
    if len(c)==2 and c[0][0]<=s<=c[1][0] and c[1][0]-c[0][0]<2*lim:
        f=(s-c[0][0])/max(1e-6,c[1][0]-c[0][0]); return (c[0][1]+f*(c[1][1]-c[0][1]),c[0][2]+f*(c[1][2]-c[0][2]))
    b=min(c,key=lambda q:abs(q[0]-s)); return b[1:3] if abs(b[0]-s)<=lim else None
def ds(p,q): return None if not p or not q else math.hypot(p[0]-q[0],p[1]-q[1])
fm=lambda p:'(%.0f,%.0f)'%p if p else '-'
n1=lambda v:'-' if v is None else '%.0f'%v
def npc(o,i):
    v=o['act'].get(i); return (v.get('name') if isinstance(v,dict) else v) or ''
ALL=[]
if __name__=='__main__':
    for r in RUNS:
        o=load(r); f=fight(o)
        if not f: continue
        a,e=f; ev=o['ev']; P=tracks(o,a,e)
        short=lambda g:(lambda q:q[0][:3]+'-'+q[1][:4])(o['pl'][g]['spec'].split('-')) if g in o['pl'] else str(g)
        boss=next((k for k in P if 'Sentinel of Winter' in str(npc(o,k[0]))),None); tank=next(g for g in o['pl'] if o['pl'][g]['role']=='tank')
        F=[x['s'] for x in ev['CastsEnemies'] if x['abilityGameID']==1235783 and x['type']=='cast' and a<=x['s']<=e]
        print('##',r,'+%d'%RUNS[r],'%.0f s'%(e-a),'tank',short(tank),'dealers',[short(g) for g in o['pl'] if g!=tank])
        core=[k for k in P if 'Shivercore' in str(npc(o,k[0]))]
        for ci,s0 in enumerate(F):
            print(' cycle',ci,'at %.1f'%(s0-a),'boss',' '.join('%+d%s'%(q,fm(at(P[boss],s0+q))) for q in(-12,-6,0,5,10,20)),'tank',' '.join('%+d%s'%(q,fm(at(P[(tank,None)],s0+q))) for q in(-6,0,5,10,20)))
            last=0
            for c in core:
                t=P[c]
                if not(s0-1<=t[0][0]<=s0+30): continue
                D=[x for x in ev['DamageDoneFriendlies'] if x['targetID']==c[0] and x.get('targetInstance')==c[1]]
                dead=t[-1][0]; pos=t[0][1:3]; tot=C.Counter()
                for x in D: tot[short(x['sourceID'])]+=x.get('amount',0)
                last=max(last,dead); T=sum(tot.values()) or 1
                pl=sorted((n1(ds(at(P[(g,None)],s0+1.5),pos)),short(g)) for g in o['pl'])
                print('   core %s first hit %+.1f dead %+.1f hp %s boss yd at +2 %s, at death %s; dmg %s; players yd at spawn %s'%(fm(pos),t[0][0]-s0,dead-s0,t[-1][3],n1(ds(at(P[boss],s0+2),pos)),n1(ds(at(P[boss],dead),pos)),{k:'%d%%'%(100*v/T) for k,v in tot.most_common(5)},pl))
                ALL.append((r,ci,dead-s0,ds(at(P[boss],s0+2),pos),ds(at(P[boss],dead),pos)))
            for x in ev['DamageTakenFriendlies']:
                if x['abilityGameID'] in(1263590,1263597) and x['type']=='damage' and s0<=x['s']<=s0+40:
                    g=x['targetID']; q=w(x) if 'x' in x and x.get('resourceActor')==2 else at(P[(g,None)],x['s'])
                    mv=[('%.1f'%(y['s']-x['s']),MOVE.get(y['abilityGameID'])) for y in ev['CastsFriendlies'] if y['sourceID']==g and y['abilityGameID'] in MOVE and x['s']-6.2<=y['s']<=x['s']]
                    dd=[ds(at(P[(g,None)],x['s']+k),q) for k in(-6,-5,-4,-3,-2,-1)]
                    print('   %s %+.1f %s at %s, yd from there 6..1 s before %s, move casts %s'%('RIMESHATTER' if x['abilityGameID']==1263590 else 'RIME DETONATION',x['s']-s0,short(g),fm(q),[n1(v) for v in dd],mv))
            if '-c' in sys.argv:
                for g in o['pl']:
                    L=[('%.1f'%(y['s']-s0),nm(o,y['abilityGameID']),'>core' if (y.get('targetID'),y.get('targetInstance')) in core else '') for y in ev['CastsFriendlies'] if y['sourceID']==g and y['type']=='cast' and s0-3<=y['s']<=max(last,s0+8)]
                    print('     casts',short(g),' '.join(''.join((t,' ',str(n),c,';')) for t,n,c in L))
    import statistics as S
    for lab,sel in (('+20',lambda r:RUNS[r]==20),('+21..25',lambda r:RUNS[r]>20)):
        by=C.defaultdict(list)
        for r,c,d,b0,b1 in ALL:
            if sel(r): by[r,c].append((d,b0,b1))
        fst=[min(v)[0] for v in by.values()]; snd=[max(v)[0] for v in by.values() if len(v)>1]
        print(lab,'cycles',len(by),'first core dead med %.1f max %.1f; second med %.1f p90 %.1f max %.1f'%(S.median(fst),max(fst),S.median(snd),sorted(snd)[int(.9*len(snd))],max(snd)),'boss yd at second core death med',S.median([max(v)[2] for v in by.values() if len(v)>1 and max(v)[2] is not None]))
