import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
import pageload
p=pageload.shared().load(sys.argv[1]); open(sys.argv[2],'w').write(p.html); print(len(p.html))
