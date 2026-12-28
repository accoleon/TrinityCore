from h import *
# ser.py pull: every refusal row for that next pull, 26218741
n=int(sys.argv[1]); r=sys.argv[2] if len(sys.argv)>2 else '26218741'
for i in sorted(K):
    if K[i][1]!=r: continue
    s=K[i][0]; o=[]; pulled=0
    for t,p in c.execute("select t,payload from event_row where instance_id=? and feature='pull' and type='leftover' order by t",(i,)):
        d=json.loads(p); w=d.get('why','')
        if w.startswith(f'{n}:') or d.get('route_pull')==n:
            o.append(f"  {(t-s)/1000:.0f} {d['result']} {w} n{d.get('creatures')} hp {d.get('fought_health',0):.1f} fs{d.get('fought_s',0):.0f} arr{d.get('arrive_s',0):.0f} ch{d.get('chance',-1):.2f}/{d.get('added_chance',-1):.2f} sv{d.get('saved_s',0):.0f} yd{d.get('beside_yd',0):.0f} mana{d.get('healer_mana_pct',0):.0f}")
    print('a'+'abcdefghijklmn'[i-1]); print('\n'.join(o))
