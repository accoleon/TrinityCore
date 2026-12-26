"""Damage taken (health and shields, millions) of each member in the second gather: the logs between the first hit of the second gather's Spirit pack and its death, ours in the
same window; Razor Dive strikes and members struck. taken.py DB KEY[,KEY]"""
import pickle,sys,collections as C,statistics as S
sys.path.insert(0,'.')
from ab import ours
def logs():
    out={}
    for r in ('22980036','23320902','23351536','24460440','24953478','26019547','26582959','26968381','26976463','27177711','27217303','27263458'):
        o=pickle.load(open(f'../ref/{r}.pkl','rb')); ac=o['actors']; pl=o['players']
        h=[t for t,e in o['DamageDone','Friendlies'] if ac.get(e.get('targetID'),(0,))[0]==245855 and t>75]
        if not h: continue
        # the Spirit's fight: hits without a gap of 12 s
        a=b=h[0]
        for t in h[1:]:
            if t-b>12: break
            b=t
        d=C.Counter(); n=C.Counter(); f=C.Counter()
        for t,e in o['DamageTaken','Friendlies']:
            if a-8<=t<=b and e.get('targetID') in pl:
                x=(e.get('amount') or 0)+(e.get('absorbed') or 0); d[e['targetID']]+=x; 
                if e.get('abilityGameID')==1238439: n[e['targetID']]+=1
                if e.get('abilityGameID')==1238725: f[e['targetID']]+=1
        sp=lambda g: pl[g].get('spec') if isinstance(pl[g],dict) else pl[g]
        out[r]=(b-a,sorted([round(v/1e6,2) for v in d.values()],reverse=True),sum(n.values()),len(n),sum(f.values()),o.get('level'),[ (sp(g),round(v/1e6,2)) for g,v in d.most_common()])
    return out
if __name__=='__main__':
    L=logs()
    for r,v in L.items(): print('log',r,v[5],f'Spirit {v[0]:.0f} s',v[1],'bleed ticks',v[2],'on',v[3],'Feast',v[4],v[6])
    for d,rn,k,i,st,lv,rt,mem in ours(f'../db/{sys.argv[1]}.sqlite'):
        if int(k) not in map(int,sys.argv[2].split(',')): continue
        b=d.execute("select c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name='Spirit of Hunger' and u.guid like '%E5' order by 1",(rn,i)).fetchone()
        if not b: continue
        dd=C.Counter(); n=C.Counter(); f=0
        for g,sp,hr,ab in d.execute("select guid,spell,health_removed,absorbed from damage_taken where run_id=? and instance_id=? and t between ? and ?",(rn,i,b[0]-8000,b[1])):
            if g in mem: dd[g]+=(hr or 0)+(ab or 0); n[g]+=sp==1238439; f+=sp==1238725
        print('ours',rt,lv,k,f'Spirit {(b[1]-b[0])/1000:.0f} s',sorted([round(v/1e6,2) for v in dd.values()],reverse=True),'bleed ticks',sum(n.values()),'on',sum(v>0 for v in n.values()),'Feast',f,[(mem[g][0],round(v/1e6,2)) for g,v in dd.most_common()])
