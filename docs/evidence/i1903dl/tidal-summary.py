import re,sys,statistics as st
L=open(sys.argv[1]).read().splitlines()
casts=[l for l in L if 'Shaman.cast_time' in l and ' triggered 0 ' in l]
trig=[l for l in L if 'Shaman.cast_time' in l and ' triggered 1 ' in l]
def f(l,k): return int(re.search(k+r' (-?\d+)',l).group(1))
up=[l for l in casts if f(l,'tidal_waves_at_start')]
print('hardcast HW/CH',len(casts),'tidal up at start',len(up), 'pct %.0f'%(100*len(up)/max(1,len(casts))))
for name,s in (('up',up),('down',[l for l in casts if not f(l,'tidal_waves_at_start')])):
    r=[f(l,'computed_ms')/f(l,'hasted_base_ms') for l in s if f(l,'hasted_base_ms')]
    if r: print(name,'n',len(r),'median computed/hasted_base %.3f'%st.median(r),'min %.3f max %.3f'%(min(r),max(r)),'median real_ms',st.median(f(l,'real_ms') for l in s))
print('triggered HW/CH',len(trig),'with tidal up',sum(f(l,'tidal_waves_at_cast') for l in trig))
from collections import Counter
print('consumed by',Counter((re.search(r'spell (\d+) triggered (\d)',l).groups()) for l in L if 'tidal_waves_consumed' in l))
print('granted',Counter(re.search(r'granted (\d+) stacks (\d+)',l).groups() for l in L if "Shaman.tidal_waves '" in l))
