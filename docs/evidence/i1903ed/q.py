import sys,sqlite3
c=sqlite3.connect('file:%s?mode=ro&immutable=1'%sys.argv[1],uri=True)
for r in c.execute(sys.argv[2]): print(r)
