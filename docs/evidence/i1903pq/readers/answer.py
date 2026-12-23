"""What the struck member does in the 3 s from a run of strikes on it (tank alive): its casts, whether a defensive stood, and where it was from the tank."""
import json,pickle,collections as C
E=json.load(open('eps2.json')); by=C.defaultdict(list)
for o in E:
    if o['cause'][0] in '4567': by[o['key']].append(o)
D={'Subtlety':{1966,5277,31224,1856,20594,185311},'Arms':{118038,23920,97462,190456},'Elemental':{108271,58875,198103,108281},'Holy':{498,642,1022,6940,633}}
S=C.defaultdict(C.Counter); cs=C.defaultdict(C.Counter); yd=C.defaultdict(list)
for k,os in by.items():
    P=pickle.load(open('pk/%s.pkl'%k,'rb')); m=P['mem']; ev=[e for e in P['ev'] if e[2]=='rotation' and e[3] in('cast_verified','cast_unverified') or (e[2],e[3])==('metrics','aura')]
    for o in os:
        w=o['who']; st=C.Counter(); up=set()
        for e in ev:
            if m.get(e[1])!=w: continue
            if e[2]=='metrics' and e[0]<=o['t0'] and e[0]>o['t0']-15 and e[4]['spell'] in D.get(w,()): 
                (up.add if e[4]['what']=='apply' else up.discard)(e[4]['spell'])
            if e[2]=='rotation' and o['t0']-1.5<e[0]-e[4].get('read_ms',300)/1000<=o['t0']+3: st[e[4]['spell']]+=1
        S[w]['runs']+=1; S[w]['defensive up at the first blow']+=bool(up); S[w]['defensive cast -1.5..3 s']+=any(s in D.get(w,()) for s in st); S[w]['avoided first (0 damage)']+=o['dmg']==0
        yd[w].append(o['yd']); cs[w].update(st.keys()); S[w]['dmg>.3']+=o['dmg']>.3
for w in S: y=sorted(yd[w]); print(w,dict(S[w]),'yd to tank q25/50/75',[y[int(len(y)*q)] for q in(.25,.5,.75)],cs[w].most_common(8))
