"""squall.py ARCHIVE...: every hit of Raging Squall 1235635 on a member (time, member, health removed and absorbed in thousands, place) and the number of casts."""
import sqlite3,sys
for db in sys.argv[1:]:
  c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
  n=0;casts=0
  names={g:(x,s) for g,x,s in c.execute('select guid,name,spec from keystone_member')}
  for t,g,h,a,x,y in c.execute("select t,guid,health_removed,absorbed,x/100.,y/100. from damage_taken where spell=1235635 order by t"):
    n+=1
    print(t%10000000,names.get(g),h//1000,a//1000,round(x,1),round(y,1))
  casts=c.execute("select count(distinct s.unit||'/'||(s.t/8000)) from creature_sample s where s.spell=1235623").fetchone()[0]
  print('hits',n,'casts about',casts)
