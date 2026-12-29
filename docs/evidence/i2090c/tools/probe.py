#!/usr/bin/env python3
"""probe.py <char> <label> <prediction> key=value...: resend a hand-built SMSG_PET_SPELLS_MESSAGE, then read the client.
fam spec time cmd flag react; bar=spell:type,.. ; w=<u32 words after ActionButtons, each N, 0xN, spell:type or VALUE*COUNT>; hex=<bytes after them>; pre=<whole body after the guid as hex>"""
import sys,struct,subprocess,os,json,time
R='/home/accoleon/wowmidnight/'; S='i2090c'; W=f'{R}stacks/active/{S}/logs/worldserver/'; D=f'{R}stacks/active/{S}/tree/docs/evidence/{S}/'
BOOK=(2649,16827,17253,49966,54049,61684,263934,94019,8875,65220)
char,label,pred=sys.argv[1:4]; k=dict(a.split('=',1) for a in sys.argv[4:])
g=lambda n,d:int(str(k.get(n,d)),0)
def words(s):
    out=[]
    for a in s.split(','):
        if not a: continue
        n=1
        if '*' in a: a,n=a.split('*')
        v=int(a.split(':')[0])|int(a.split(':')[1],16)<<24 if ':' in a else struct.unpack('<I',struct.pack('<f',float(a[1:])))[0] if a[0]=='f' else int(a,0)
        out+=[v&0xffffffff]*int(n)
    return struct.pack(f'<{len(out)}I',*out)
b=struct.pack('<HHIBBB',g('fam',4),g('spec',0),g('time',0),g('cmd',1),g('flag',0),g('react',1))
b+=words(k.get('bar','2:7,1:7,0:7,94019:1,61684:c1,16827:c1,2649:c1,2:6,1:6,0:6'))+words(k.get('w',''))+bytes.fromhex(k.get('hex',''))
if 'pre' in k: b=bytes.fromhex(k['pre'])
def obs(*a): return subprocess.run([R+'tools/observe/observe',S,'wth',*a,'--timeout','10'],capture_output=True,text=True,cwd=R)
# the reader is set up in the client in parts, a request holds 255 characters
SETUP=(
 "L={%s} function B() local o={} for _,i in ipairs(L) do if C_SpellBook.IsSpellInSpellBook(i,1) then o[#o+1]=i end end return table.concat(o,' ') end return 1"%','.join(map(str,BOOK)),
 "function C() local c={} for _,i in ipairs(L) do local d=C_Spell.GetSpellCooldown(i) if d and d.duration>1.6 then c[#c+1]=i..'/'..math.floor(d.duration*10)/10 end end return table.concat(c,' ') end return 1",
 "function A() local a={} for i=1,10 do local n,_,_,_,_,_,s=GetPetActionInfo(i) local _,d=GetPetActionCooldown(i) a[i]=tostring(s or n)..(d and d>0 and '/'..math.floor(d*10)/10 or '') end return table.concat(a,' ') end return 1")
LUA="if not A then return 'setup' end return 'book',B(),'cd',C(),'bar',A()"
def mem(c):
    return subprocess.run(['docker','exec','-u','0','-i',f'wow-{S}-client','sh','-c','p=$(ps -eo rss,pid,comm | grep Wow.exe | sort -n | tail -1 | awk "{print \\$2}"); '+c],capture_output=True,text=True).stdout.split()
h0=mem('echo 5 > /proc/$p/clear_refs; grep VmHWM /proc/$p/status')
open(W+'petraw','w').write(b.hex()); open(W+'petsend','w').close()
for _ in range(50):
    if not os.path.exists(W+'petsend'): break
    time.sleep(.1)
sent=not os.path.exists(W+'petsend'); time.sleep(1); os.remove(W+'petraw')
t=time.time(); p=obs('get',char,'ping'); t=time.time()-t; h1=mem('grep VmHWM /proc/$p/status')
peak=(int(h1[1])-int(h0[1]))//1024 if len(h0)>1 and len(h1)>1 else 'gone'
r=p
if p.returncode==0:
    r=obs('eval',char,LUA)
    if 'setup' in r.stdout:
        for x in SETUP: obs('eval',char,x)
        r=obs('eval',char,LUA)
rss=subprocess.run(['docker','exec','-i',f'wow-{S}-client','sh','-c','ps -eo rss,comm | grep Wow.exe | sort -n | tail -1'],capture_output=True,text=True).stdout.split()
line=(f"{time.strftime('%H:%M:%SZ',time.gmtime())} {label} | {' '.join(sys.argv[4:])} | predicted: {pred} | "
 f"{'NOT SENT' if not sent else 'ANSWERED' if p.returncode==0 else 'FROZE'} ping={t:.1f}s peak=+{peak}MB rssKB={rss[0] if rss else 'gone'} {(r.stdout or r.stderr).strip()[-420:]}")
print(line); open(D+'probes.txt','a').write(line+'\n'); sys.exit(p.returncode!=0)
