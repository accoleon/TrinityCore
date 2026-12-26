"""Ancient Arts at each Secret Technique: stored Shadow Techniques, combo points, seconds since the last Ancient Arts and what was pressed before. aa.py ROUTE KEYS"""
from aur import *; DB_=os.environ.get('SH_DB','/tmp/sh/rs.sqlite')
r=sys.argv[1]; keys=sys.argv[2].split(',')
for s,au in [(load_ref(r),ref_au(r)['Rogue-Subtlety'])]+[(o,our_au(DB_,o)['Rogue-Subtlety']) for o in load_ours(DB_,r) if o.name in keys]:
    aa=[(x[0],x[1]) for x in au.get(1269163,[])]
    T_=sorted({round(c[0],1) for c in s.casts if c[2]==280719 and 0<=c[0]<620})
    N=struck(s); ok=0; out=[]
    for t in T_:
        have=any(d[2]==1269560 and t-.1<=d[0]<t+3 for d in s.dmg); ok+=have
        prev=[SPELLS.name(c[2])[:14]+f'{c[0]-t:.1f}' for c in s.casts if c[1]=='Rogue-Subtlety' and t-6<c[0]<t-.05]
        last=max([z for a,z in aa if z<=t+.3] or [0])
        sb=any(x[0]<=t<=x[1] for x in au.get(121471,[]))
        if not have: out.append(f'   {t:.0f} bin{N.get(int(t))} {"SB" if sb else ""} last AA ended {t-last:.0f}s ago | '+', '.join(prev))
    print(s.name,f'Techniques {len(T_)} with the clone {ok}; AA gained {len([1 for a,z in aa if 0<=a<620])}'); print('\n'.join(out))
