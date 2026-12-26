"""round.py ARCHIVE: per key: deaths, The Hoardmonger's begin and end (s of the key), gathering uses missed, errands given and lost to a creature"""
import os,sys,json,statistics as S
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from common import *
BG=[];KL=[];D=0;W=0
for k,(lab,run,inst,start,end) in KEYS.items():
    if ROUTE[k]!='log-22980036': continue
    b=boss_at(k); e=c.execute("select ended_ms,result from encounter where run_id=? and instance_id=? and name='The Hoardmonger' order by ended_ms desc",(run,inst)).fetchone()
    gl=','.join(map(str,guids(k)))
    d=[(round(sec(k,t)),SPEC.get(MEMBERS[g][2]),n) for t,g,n in c.execute(f"select d.t,d.guid,u.name from damage_taken d left join unit u on u.id=d.source where d.run_id=? and d.killed=1 and d.guid in ({gl}) and d.t between ? and ? order by d.t",(run,start,min(end,start+620000)))]
    miss=[(round(sec(k,t)),p.get('use_entry')) for t,_,p in rows(k,'gate','use_end') if p.get('result')!='landed' and p.get('use_entry')!=245821]
    lost=sum(1 for t,g,p in rows(k,'controller','order') if p.get('kind')=='gate' and p.get('state')=='cancelled' and p.get('reason')=='busy')
    BG.append(sec(k,b) if b else 9999); KL+=[sec(k,e[0])] if e and 'wipe' not in str(e[1]).lower() else []
    D+=len(d); W+=len(d)>=5
    print(lab,'boss',round(sec(k,b)) if b else '-','end',(round(sec(k,e[0])),e[1]) if e else '-','missed',miss,'errands',len(rows(k,'gate','errand')),'lost',lost,'none',len(rows(k,'gate','none')),'deaths',d)
print('begin median',S.median(BG) if BG else '-','end median',S.median(KL) if KL else '-',len(KL),'of',len(BG),'deaths',D,'keys with five',W)
