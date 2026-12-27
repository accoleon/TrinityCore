import subprocess,re,sys
def ask(pts):
    out={}
    for i in range(0,len(pts),40):
        l='\n'.join('bots walkprobe Mogrunxap %.2f %.2f %.2f'%p for p in pts[i:i+40])
        r=subprocess.run(['tools/observe/observe','i1903yc','console',l],capture_output=True,text=True,cwd='/home/accoleon/wowmidnight')
        for m in re.finditer(r'walkprobe map (\d+) \(([-\d.]+),([-\d.]+),([-\d.]+)\).*? height=(\S+)',r.stdout): out[(float(m[2]),float(m[3]),float(m[4]))]=(int(m[1]),float(m[5]))
    return out
def table(title,xs,ys,z):
    o=ask([(x,y,z) for y in ys for x in xs]); print('\n# '+title+f' (floor found searching down from z {z}); rows y, columns x; map',{v[0] for v in o.values()}); print('          '+''.join('%8.2f'%x for x in xs))
    for y in ys: print('%9.2f '%y+''.join('%8s'%(('%.2f'%o[(x,y,z)][1]) if (x,y,z) in o and o[(x,y,z)][1]>-1000 else '?') for x in xs))
fr=lambda a,b,s:[round(a+i*s,2) for i in range(int(round((b-a)/s))+1)]
table('the Paladin of i1903xt at 4868.43 -4849.22 -54.14',[4862.63,4866.43,4867.43,4867.83,4868.43,4869.03,4869.43,4870.43],fr(-4853,-4846,0.5)+[-4849.22],-52.14)
table('Beltunurl of i1903xo at 4881.71 -4851.62 -54.96 and its refused spots',[4877.7,4879.86,4881.71,4883.13,4885.7,4888.71],fr(-4853.5,-4843.5,0.5),-52.96)
table('Beltukelc of i1903xf',[4860,4862.61,4865,4867.33],fr(-4853.5,-4843.5,0.5),-51.93)
