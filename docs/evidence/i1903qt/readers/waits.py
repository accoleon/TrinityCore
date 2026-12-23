import sys,pickle,json,collections as C
sys.path.insert(0,'/tmp/qt/docs/evidence/i1903qf/readers'); import mj
for P in mj.load('/tmp/qt/w/p'):
    last=C.defaultdict(lambda:None); 
    print('==',P['s'])
    for e in P['ev']:
        if e[2]=='pull' and e[3]=='chain':
            d=e[4]; r=d.get('result','')
            if 'wait' in r or 'hold' in r or 'go' in r or r in('stand_moved',):
                print(f"  {e[0]:6.0f} {r} why={d.get('why')} chain={d.get('chain')} leg={d.get('leg')} held={d.get('held_ms')} party_ms={d.get('party_ms')} entry={d.get('entry')} near={d.get('near')} leg_yd={d.get('leg_yd')}")
