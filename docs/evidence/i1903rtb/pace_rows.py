"""The rows of routes 17-20 of bot_dungeon_pace from log_reach.json, put behind the file's other rows: python3 pace_rows.py bots_2_data_bot_dungeon_pace.sql

log_reach.json: the `reach` of each log in the report of `mplus-run report`; of 24504698, which that report cannot read, the kills of
`mplus-compare kills --more-refs 24504698` (a creature kind's median second after the gather's stand) with the forces of the guide's `route` lines."""
import json,re,sys
from pathlib import Path
ROUTES=[(17,'27700909'),(18,'27915621'),(19,'24504698'),(20,'26218741')]
PACE=1.19   # the keys of these routes without a wipe at their first boss's end, over the log's second: 1.04 1.08 1.11 1.19 1.19 1.25 1.26 1.30
logs=json.loads((Path(__file__).parent/'log_reach.json').read_text()); rows=[]
for route,run in ROUTES:
    r=logs[run]; need=r['forces_need']; last=(-1,-1); out={}
    for t in sorted({t for t,_ in r['forces']}|set(r['bosses'])|{r['time']}):
        f=min(need,int(max([n for x,n in r['forces'] if x<=t],default=0))); b=sum(x<=t for x in r['bosses'])
        if t==r['time']: f,b=need,len(r['bosses'])
        if b!=last[1] or f-last[0]>=15 or (f==need and last[0]<need): out[round(t)]=(f,b); last=(f,b)
    if max(out)!=round(r['time']) and out[max(out)]==(need,len(r['bosses'])): out.pop(max(out))
    out[round(r['time'])]=(need,len(r['bosses']))
    rows+=[f'(2825, {route}, {t}, {f}, {b}, {PACE})' for t,(f,b) in sorted(out.items())]
path=Path(sys.argv[1]); kept=[l for l in path.read_text().rstrip().rstrip(';').split('\n') if not re.match(r'\(2825, (17|18|19|20), ',l)]
kept[-1]=kept[-1].rstrip(',')+','
path.write_text('\n'.join(kept)+'\n'+',\n'.join(rows)+';\n')
