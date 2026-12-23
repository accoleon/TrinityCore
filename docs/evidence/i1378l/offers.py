import subprocess
q="SELECT Zone,Difficulty,TargetIndex,QuestID,Comment FROM prey_hunt_target ORDER BY QuestID,Zone"
r=subprocess.run(['/home/accoleon/wowmidnight/tools/observe/observe','i1378l','db','--database','world',q],capture_output=True,text=True).stdout.split('\n')
T=[l.split('\t') for l in r[1:] if l.count('\t')>=4]
for p in (20810,20811):
    used=set(); out=[]
    for z in '1234':
        for d in '123':
            c=[t for t in T if t[0]==z and t[1]==d and t[2] not in used]
            t=c[p%len(c)]; used.add(t[2]); out.append((z,d,t[3],t[4]))
    print(p); [print('  ',*o) for o in out]
