"""The failed points of an accept report. usage: failrows.py REPORT.json"""
import json,sys
o=json.load(open(sys.argv[1])); f=[p for p in o['points'] if p['verdict']=='fail']; print(len(f),'failed points: boss, spell, measure, ours, reference at our lengths, ratio')
s=lambda x:str(x)[:7]
for c in o['casts']:
    for m,u,r in (('count','ours_casts','expected_casts'),('first','ours_first','ref_first'),('interval','ours_interval','ref_interval')):
        if c[m]=='fail': print(f"{c['boss']:20} {c['ability']:24} {m:20} {s(c[u]):>10} {s(c[r]):>10} {s(c[m+'_ratio'])[:4]:>6}")
for d in o['damage']:
    for sp,c in d['specs'].items():
        if c['verdict']=='fail': print(f"{d['boss']:20} {d['ability']:24} {sp:20} {c['ours']/1e3:9.0f}k {c['expected']/1e3:9.0f}k {'ref 0' if not c['ratio'] else format(c['ratio'],'.2f'):>6}")
T={b['boss']:b['ref_time'] for b in o['bosses']}
for k in o['keystone']:
    for b,v in k['bosses'].items():
        if v['kill_verdict']=='fail': print(f"{b:20} {'kill time':24} {k['party']:20} {v['kill_time']:10.1f} {T[b]:10.1f} {v['kill_ratio']:6.2f}")
