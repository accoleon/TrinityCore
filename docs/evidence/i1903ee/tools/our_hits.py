"""Our creatures' hits on bots in map 2825 from telemetry files (Combat damage taken).
Usage: our_hits.py OUT.json EVENTS.sqlite ...   -> [[file, run, entry, name, spell, kind, outcome, original, clean, vers_dr, taken_auras, damage, absorbed, guid]]; `original` of a spell is after armor, versatility and damage-taken auras, before absorbs"""
import sys,json,sqlite3
out=[]
for f in sys.argv[2:]:
    c=sqlite3.connect('file:%s?mode=ro'%f,uri=True)
    for run,guid,p in c.execute("select run_id,guid,payload from event where feature='damage' and type='taken'"):
        d=json.loads(p)
        if '-2825-' not in d['source_guid']: continue
        out.append([f.split('/')[-1],run,d['source_entry'],d['source'],d['spell'],d['kind'],d['outcome'],d['original'],d.get('clean',0),d.get('vers_dr'),d.get('taken_auras'),d['damage'],d['absorbed'],guid])
json.dump(out,open(sys.argv[1],'w')); print(len(out))
