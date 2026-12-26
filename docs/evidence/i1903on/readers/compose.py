# set.stage of 13 full keys: 8 of route blood, 2 of log-24460440, 1 of each other route. args: i1903oj set.stage, out
import re,sys,subprocess,pathlib,importlib.util
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/mplus-run')
spec=importlib.util.spec_from_file_location('play','/home/accoleon/wowmidnight/tools/mplus-run/play.py'); m=importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
parties=m.split_parties(open(sys.argv[1]).read())
route=lambda t: re.search(r'keystone_route\s+(\S+)',t)[1]
first={}
for t in parties: first.setdefault(route(t),t)
order=['blood','log-23320902','log-23351536','log-24460440','log-24953478','blood','blood','log-24460440','blood','blood','blood','blood','blood']
out=[]
for i,r in enumerate(order):
    t=first[r]
    for name in re.findall(r'^bot (\S+)',t,re.M): t=re.sub(rf'\b{name}\b',name[:-1],t)
    f=pathlib.Path(f'p{i}.stage'); f.write_text(t)
    s='b'+chr(97+i)
    t=subprocess.run(['/home/accoleon/wowmidnight/tools/stage-library/stage-library','suffix',str(f),s],capture_output=True,text=True,check=True).stdout
    print(s,r,re.search(r'^party .*',t,re.M)[0]); out.append(t); f.unlink()
open(sys.argv[2],'w').write('\n'.join(out))
