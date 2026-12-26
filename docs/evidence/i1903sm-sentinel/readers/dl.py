import sqlite3,sys,json,collections as C
_a=sys.argv[:]
from ob import NAMES
import re; sys.argv=_a
def names():
    out={}
    try:
        for l in open('spn.txt'): a,b=l.rstrip('\n').split('\t'); out[int(a)]=b
    except OSError: pass
    return out
SN=names()
nm=lambda s:NAMES.get(s) or SN.get(s) or str(s)
def fights(d,b):
    for eid,run,inst,a,e,res in d.execute('select id,run_id,instance_id,opened_ms,ended_ms,result from encounter where encounter_id=? order by opened_ms',(b,)).fetchall():
        ks=d.execute('select id,level,route,started_ms from keystone_run where run_id=? and instance_id=? and started_ms<? order by started_ms desc',(run,inst,a)).fetchone()
        if ks: yield eid,run,inst,a,e,res,ks
if __name__=='__main__':
    back=float(sys.argv[3]) if len(sys.argv)>3 else 6
    for db in sys.argv[2].split(','):
        d=sqlite3.connect(f'../db/{db}.sqlite')
        for eid,run,inst,a,e,res,ks in fights(d,{'H':3207,'S':3208}[sys.argv[1]]):
            M={g:(s,r,n) for g,s,r,n in d.execute('select guid,spec,role,name from keystone_member where keystone_run=?',(ks[0],))}
            n=0
            for t,g in d.execute('select t,guid from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ? order by t',(run,inst,a-1000,e+1000)).fetchall():
                if g not in M: continue
                n+=1
                if n>int(sys.argv[4] if len(sys.argv)>4 else 9): break
                print(f'== {db} i{inst} {ks[2]} +{ks[1]} key {(t-ks[3])/1000:.1f} fight {(t-a)/1000:.1f}/{(e-a)/1000:.0f} {res} {M[g]}')
                L=[]
                for tt,sp,o,hr,ab,hp,mx,k,x,y in d.execute('select t,spell,original,health_removed,absorbed,hp,max_hp,killed,x/100.0,y/100.0 from damage_taken where guid=? and t between ? and ? order by t',(g,t-back*1000,t)):
                    L.append((tt,'hit %s -%d%% abs %d%% hp %d%%%s'%(nm(sp or 0),100*(hr or 0)/mx,100*(ab or 0)/mx,100*(hp or 0)/mx,' KILLED' if k else '')))
                for tt,sp,ef,hp,mx,w in d.execute('select t,spell,effective,target_hp,target_max_hp,h.guid from heal_done h join unit u on u.id=h.target where u.low=? and h.instance_id=? and t between ? and ? and effective>0',(g,inst,t-back*1000,t)):
                    L.append((tt,'  heal %s +%d%% by %s'%(nm(sp),100*ef/(mx or 1),M.get(w,('?',))[0])))
                for tt,sp in d.execute("select t,json_extract(payload,'$.spell') from event_row where guid=? and instance_id=? and type in ('cast_verified','external_cast') and feature='rotation' and t between ? and ?",(g,inst,t-back*1000,t)): L.append((tt,'    cast %s'%nm(sp)))
                for x in sorted(L): print('   %6.1f %s'%((x[0]-t)/1000,x[1]))
