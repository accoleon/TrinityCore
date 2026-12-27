"""make_stage.py WAVE.stage OUT N: the first N parties of i1903xk-kicks/wave.stage (log-22980036, +21), begun before pull 39 (a Stormbound Mystic, two Grizzled Warbringers)."""
import re,sys
t=open(sys.argv[1]).read().replace('pulls_done 35','pulls_done 38')
parts=re.findall(r'(?ms)^bot .*?^party .*?(?=^\s*$|\Z)',t)[:int(sys.argv[3])]
open(sys.argv[2],'w').write('# readers/make_stage.py: parties of log-22980036 at +21, the route\'s pulls 1 to 38 dead\n\n'+'\n\n'.join(p.strip('\n') for p in parts)+'\n')
print(len(parts),'parties')
