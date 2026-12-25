"""bot_dungeon_pace's rows from the `logs` of a stored mplus-run report.json: python3 pace_rows.py report.json > bots_2_data_bot_dungeon_pace.sql"""
import json,sys
ROUTES=[(1,'26968381',.92),(2,'22980036',1.10),(3,'26019547',1.13),(4,'26582959',1.13),(5,'26976463',1.13),(6,'27177711',1.13),(7,'27217303',1.13),(8,'27263458',1.13)]
logs=json.load(open(sys.argv[1]))['logs']; rows=[]
for route,run,pace in ROUTES:
    r=logs[run]['reach']; need=logs[run]['forces_need']; last=(-1,-1); out={}
    for t in sorted({t for t,_ in r['forces']}|set(r['bosses'])|{r['time']}):
        f=min(need,int(max([n for x,n in r['forces'] if x<=t],default=0))); b=sum(x<=t for x in r['bosses'])
        if t==r['time']: f,b=need,len(r['bosses'])
        if b!=last[1] or f-last[0]>=15 or (f==need and last[0]<need): out[round(t)]=(f,b); last=(f,b)
    out.pop(max(out)) if max(out)!=round(r['time']) and out[max(out)]==(need,len(r['bosses'])) else None
    out[round(r['time'])]=(need,len(r['bosses']))
    rows+=[f'(2825, {route}, {t}, {f}, {b}, {pace})' for t,(f,b) in sorted(out.items())]
print('-- Den of Nalorakk (map 2825): how far each route\'s log was at each second of its key. Written by the evidence script pace_rows.py.')
print('DELETE FROM `bot_dungeon_pace` WHERE `map_id` = 2825;')
print('INSERT INTO `bot_dungeon_pace` (`map_id`, `route`, `log_sec`, `forces`, `bosses`, `pace`) VALUES'); print(',\n'.join(rows)+';')
