"""mkdel.py LETTERS OUT: a stage file that deletes the wave's bots (suffixes <letter>a..<letter>f)"""
import sqlite3,sys
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903jh/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
S=[a+b for a in sys.argv[1] for b in 'abcdef']
L=['.bots delete '+n for (n,) in c.execute('select name from bot order by name') if n[-2:] in S and n.startswith(('Viad','Kuko','Tufl','Tret','Saed'))]
open(sys.argv[2],'w').write('\n'.join(L)+'\n'); print(len(L),L[:2])
