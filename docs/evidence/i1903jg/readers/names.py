"""names.py RUN: writes names.RUN.json (guid -> name) from the run's heal rows, before a later wave reuses the guids"""
import sqlite3,json,sys
c=sqlite3.connect('file:live.sqlite?mode=ro',uri=True)
M={int(a.split('-')[-1],16):b for a,b in c.execute("select distinct json_extract(payload,'$.target_guid'),json_extract(payload,'$.target') from event where run_id=? and feature='heal' and type='done' and payload like '%\"target_guid\":\"Player-%'",(int(sys.argv[1]),))}
json.dump(M,open(f'names.{sys.argv[1]}.json','w')); print(len(M))
