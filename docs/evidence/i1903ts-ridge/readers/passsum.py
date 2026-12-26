import re
T=open('pass-logs.txt').read().split('== ')[1:]
print("The logs' way past the pack the guide avoids (Terra Rumbler 12195066, Glacial Revenants 12195067, 12195068), the 100 s before the first ridge blow: Shroud of Concealment 114018 (second, spec), and each member's nearest approach to one of the three spawns (yd, second, from).")
import statistics as st
A=[];sh=0
for b in T:
    run=b.split()[0];s=re.search(r'Shroud (\[.*?\]) fast',b).group(1);sh+=s!='[]'
    m=re.findall(r'(\w+-\w+) nearest (\d+) yd at (-?\d+) s to \d+ from (\(-?\d+,-?\d+\))',b);A+=[int(x[1]) for x in m]
    print(run,'Shroud',s,'|',', '.join(f'{x[0].split("-")[1]} {x[1]} yd at {x[2]} s {x[3]}' for x in m))
print('logs',len(T),'with Shroud',sh,'members',len(A),'nearest of all',min(A),'under 25 yd',sum(a<25 for a in A),'median',st.median(A))
