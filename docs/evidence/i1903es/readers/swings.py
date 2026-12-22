"""Every creature swing (not a boss) that landed on the healer while the tank lived: where the tank's Provoke was."""
import sqlite3,json,collections,pickle,bisect
from model import RAW
T=collections.Counter(); S=collections.Counter(); np=0; per=collections.Counter()
for F in ('hd.pkl','hd_dj.pkl'):
    for d in pickle.load(open(F,'rb')):
        np+=1; c=sqlite3.connect(f"file:{d['set']}.sqlite?mode=ro",uri=True)
        P=next(p for p in pickle.load(open(f"d_{d['set']}.pkl",'rb')) if p['run']==d['run'] and p['suf']==d['suf']); tk=P['mem']['tank']; h=P['mem']['healer']
        pv=[(t-q.get('read_ms',400),q) for t,q in ((t,json.loads(p)) for t,p in c.execute(f"select t,payload from event where run_id={d['run']} and guid={tk} and map=2825 and subsystem='Combat' and feature='rotation' and type='cast_unverified' and json_extract(payload,'$.spell')=115546 and t>={d['t0']}"))]
        ad={}
        dead=[(t,ty) for t,ro,ty,q in P['deaths'] if ro=='tank']
        first={}
        for t,q in d['hits']:
            if q['spell'] or q['source'] not in RAW or q['source']=='The Hoardmonger': continue
            st=[ty for a,ty in dead if a<=t]
            if st and st[-1]=='died': T['tank dead']+=1; continue
            g=q['source_guid']; n=first[g]=first.get(g,0)+1
            a=[t-x for x,z in pv if z.get('target_entry')==q['source_entry'] and 0<=t-x<=1100]; cd=[t-x for x,z in pv if 0<=t-x<8000 and z.get('target_entry')!=q['source_entry']]; lt=[x-t for x,z in pv if z.get('target_entry')==q['source_entry'] and 0<x-t<=2500]
            k='within 1.1 s after Provoke on that entry' if a else 'Provoke on another entry in the last 8 s' if cd else 'Provoke on it within 2.5 s after' if lt else 'no Provoke'
            T[k]+=1; S[(k,'first swing' if n==1 else 'later')]+=1; per[q['source']]+=1
print('parties',np,T); print(S); print(per)
