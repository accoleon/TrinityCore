"""patrol.py FILE.sqlite...: when a Spirit of Hunger 245855 enters the fight in the keys of the route log-22980036, the member and ability of its first blow, how many live at once at most, and
the lowest health and deaths of the party until 60 s after the second one; the bot's own `engaged` row gives the spawn."""
from dives import *
from lows import nm
for f in sys.argv[1:]:
    for K in keys(f):
        if K['route']!='log-22980036': continue
        S=[(x,z,u) for u,x,y,z in K['combat'] if K['unit'][u][0]==245855];o=[]
        for x,z,u in sorted(S,key=lambda s:s[0]):
            q=min((q for q in K['dealt'] if q[2]==u),key=lambda q:q[0],default=None)
            e=min((e for e in K['ev'] if e[2]=='pull' and e[3]=='engaged' and e[4].get('name')=='Spirit of Hunger' and abs(e[0]-x)<1.5),key=lambda e:abs(e[0]-x),default=None)
            o.append(f"{x:.0f} s spawn {e[4]['spawn_id'] if e else '?'}"+(f" first blow {K['members'][q[1]][0][:4]} {nm(K,q[4])} {q[4]}" if q else ''))
        print(pathlib.Path(f).stem,K['label'],' | '.join(o))
