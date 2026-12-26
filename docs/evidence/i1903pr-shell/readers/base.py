import sqlite3,json,collections as C,bisect
DEC={104:{22812:45,61336:180},250:{48707:40,48792:120,55233:90,49028:90},257:{19236:90,586:20},261:{1966:15,5277:120},260:{1966:15,5277:120},262:{108271:90},263:{108271:90},264:{108271:90},266:{104773:180,108416:60},62:{235450:25},65:{498:60,403876:60},71:{118038:120},258:{47585:90,19236:90},268:{}}
def load(db,run):
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); out=[]
    for k,i,r,st in d.execute('select id,instance_id,route,started_ms from keystone_run where run_id=?',(run,)).fetchall():
        for g,sp in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,)).fetchall():
            H=d.execute('select t,health_removed+coalesce(absorbed,0),hp,max_hp,killed,health_removed,overkill,spell from damage_taken where run_id=? and guid=? and t>? and max_hp>0 order by t,id',(run,g,st)).fetchall()
            H=[((h[0]-st)/1000,100*h[1]/h[3],100*h[2]/h[3],h[4],100*((h[5] or 0)-(h[6] or 0))/h[3],h[7]) for h in H]
            S=[((t-st)/1000,100*hp/m) for t,hp,m in d.execute('select t,hp,max_hp from member_sample where run_id=? and guid=? and t>? and max_hp>0 order by t',(run,g,st))]
            E=[((t-st)/1000,ty,json.loads(p)) for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and t>? and (type in('cast_verified','defensive_worth','defensive_hold','defensive_forecast') or (type='cast' and payload like '%guard_plan%')) order by t",(run,g,st))]
            P=[];last={}
            for t,ty,j in E:
                s=j.get('spell')
                if ty=='cast_verified' and t-last.get(s,-99)>2: P.append((t,s)); last[s]=t
            out.append(dict(key=k,route=r,guid=g,spec=sp,H=H,S=S,E=E,P=P))
    return out
def deaths(m):
    out=[];l=-99
    for h in m['H']:
        if h[3] and h[0]-l>5: out.append(h[0]); l=h[0]
    return out
def ready(m,t,dec=None):
    o=[]
    for s,cd in (dec or DEC).get(m['spec'],{}).items():
        u=[a for a,b in m['P'] if b==s and a<=t]
        if not u or t-u[-1]>=cd: o.append(s)
    return o
