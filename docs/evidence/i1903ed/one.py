import sys
from replay import *
rule=Rule()
for a in sys.argv[1:]:
    d,r,n=a.split(':')
    for k,o in build(d).items():
        if k[0]==int(r) and o['members'] and o['members'][0].endswith(n):
            rec=PartyRec(o); tr=[]; c=run(rec,rule,tr); print(a,'casts',[x[0] for x in c],'actual',[round(x[0]) for x in o['lust']])
            print('  cap',[(round(t),j['result'],j.get('chosen'),j.get('ceiling'),j.get('reason'),j.get('outcome'),round(j.get('proj_kill_s',0)),j.get('fight_s') and round(j['fight_s'])) for t,j in o['cap'] if j['result'] in('decide','outcome')][:12])
            print('  gather',[(round(a),round(b)) for a,b in rec.gather],'fights',rec.fights()[:12])
            last=None
            for t,na,q,tk,fo in tr:
                key=(na,q['cast'],q['next'])
                if key!=last: print('   ',t,'n',na,'tk',tk,'F' if fo else '',{x:q[x] for x in('cast','worth','castw','holdw','next','nextin','nextw','sec','pace')},' '.join(q['ahead'][:6])); last=key
