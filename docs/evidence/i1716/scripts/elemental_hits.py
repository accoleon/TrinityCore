#!/usr/bin/env python3
"""Per spell of one bot from a slice bots-events.sqlite (Bot.Debug.SpellHits = 1): non-critical and critical hit counts and medians.
usage: python3 -I elemental_hits.py <bots-events.sqlite> <bot name> [<since epoch ms> [<until epoch ms>]]"""
import sqlite3,json,sys,collections,statistics
db=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
name=sys.argv[2]; since=int(sys.argv[3]) if len(sys.argv)>3 else 0
until=int(sys.argv[4]) if len(sys.argv)>4 else 2**62
(g,)=db.execute('SELECT guid FROM bot WHERE name=?',(name,)).fetchone()
by=collections.defaultdict(lambda:{'n':[],'c':[]})
for t,p in db.execute("SELECT t,payload FROM event WHERE guid=? AND feature='metrics' AND type='spellhit' AND t>=? AND t<?",(g,since,until)):
    p=json.loads(p)
    if p.get('kind') not in ('dmg','periodic'): continue
    if p.get('caster')!=name: continue
    by[(p['spell'],p.get('kind'))]['c' if p.get('crit') else 'n'].append(p['amount'])
for k,v in sorted(by.items()):
    n,c=v['n'],v['c']
    mn=statistics.median(n) if n else 0; mc=statistics.median(c) if c else 0
    print(k, 'noncrit',len(n),round(mn), 'crit',len(c),round(mc), 'ratio', round(mc/mn,2) if mn and mc else '-')
