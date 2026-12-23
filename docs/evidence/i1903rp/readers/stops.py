"""every slow stretch (under 3 yd/s for 1 s or more) of our draws and what the run did then"""
import pickle,math,sqlite3,json,sys
from collections import Counter,defaultdict
from norm import at
G=[g for g in pickle.load(open('gathers.pkl','rb')) if g['side']=='ours' and g['stand'] and g['stand']-g['contact']>=5]
D='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/rg.sqlite'; c=sqlite3.connect(f'file:{D}?mode=ro',uri=True)
gid={r[1][-2:]:r[0] for r in c.execute("select guid,name from bot where name like 'Kedrel%'")}
cause=Counter();tot=0
for g in G:
    t=g['contact'];run=[]
    B=[]
    while t+.5<=g['stand']:
        a,b=at(g['track'],t),at(g['track'],t+.5); B.append((t,math.dist(a,b)*2 if a and b else 9)); t+=.5
    tot+=len(B)*.5
    i=0
    while i<len(B):
        j=i
        while j<len(B) and B[j][1]<3: j+=1
        if j-i>=2:
            s,e=B[i][0],B[j-1][0]+.5
            rows=[]
            for tt,f,ty,p in c.execute("select t,feature,type,payload from event where run_id=2 and guid=? and t between ? and ? and ((feature='pull' and type in('chain','secure','approach')) or feature='owner' or type in('knockback','started','move','walk') or (feature='rotation' and type='cast_verified')) order by t",(gid[g['id']],int(s*1000)-1500,int(e*1000)+400)):
                d=json.loads(p)
                if d.get('result')in('party_approach',) or (f=='owner' and ty=='refused'): continue
                rows.append(f"{tt/1000-s:.1f} {ty}:{d.get('result') or d.get('caller') or d.get('spell') or d.get('why')}{'/'+str(d.get('why')) if d.get('why') and d.get('result') else ''}")
            sp=[d for tt,d in g['sp'] if s-.3<=tt<=e]
            f=sp[len(sp)//2] if sp else {}
            print(g['id'],int(s*1000),f"{e-s:.1f}s before stand {g['stand']-e:.1f} | fighting {f.get('fighting')} near {f.get('near')} on tank {f.get('on_tank')} motion {f.get('tank_motion')} hp {f.get('tank_hp_pct',0):.0f} | {' ; '.join(rows)[:420]}")
            i=j
        else: i+=1
