"""play.stage: 48 new questers over the starting zones, 24 on guide steps of higher zones, 6 bots whose guide step no route reaches, and the first 7 parties of the key set."""
import sys,re
T=sys.argv[1]; keys=open(T).read().split('\nbot ')
head,blocks=keys[0],['bot '+b for b in keys[1:]]
text=open(T).read()
bots=re.findall(r'(?ms)^bot (\S+) .*?(?=^bot |^party |\Z)',text)
out=["# 72 open-world questers of level 1 to 90, six bots whose guide step names a quest the server does not have, started during the lock, and seven parties at +21 of route log-22980036: readers/make_stage.py."]
L='abcdefghijklmnopqrstuvwxyz'
races=['human','dwarf','nightelf','gnome','draenei','worgen','pandaren alliance','human']
classes=['warrior','hunter','mage','priest','rogue','monk']
n=0
for r,race in enumerate(races):
    for c,cl in enumerate(classes):
        out.append(f"bot Questora{L[r]}{'ijklun'[c]} {race} {'female' if n%2 else 'male'} {cl} 1\n  goal questing"); n+=1
Z="Leveling Guides\\Midnight (80-90)\\Full Zones (Story + Side Quests)\\"
high=[(81,"at 0 7292 -4253 84.5",'  quest 86739 held\n  route "'+Z+'Eversong Woods (Full Zone)" step 169'),
      (86,"at 2694 -802.0 -1839.3 911.0",'  quests rewarded 90615\n  quest 90616 held\n  route "'+Z+'Harandar (Full Zone)" step 21'),
      (84,"",'  route "'+Z+'Zul\'Aman (Full Zone)" step 1'),
      (14,"",'  route "Leveling Guides\\Classic (1-70)\\Eastern Kingdoms\\Westfall (5-70)" step 1'),
      (11,"",'  route "Leveling Guides\\Battle for Azeroth (10-70)\\Kul Tiras\\Tiragarde Sound (10-70)" step 1'),
      (20,"",'  route "Leveling Guides\\Dragonflight (10-70)\\Full Zones (Story + Side Quests)\\Intro & The Waking Shores (Full Zone)" step 1')]
specs=[('human paladin retribution'),('dwarf hunter beastmastery'),('human mage frost'),('dwarf warrior fury')]
for h,(lv,at,route) in enumerate(high):
    for s,sp in enumerate(specs):
        out.append(f"bot Highgora{L[h]}{L[s+8]} {sp} {lv}\n  gear provision dps normal\n"+(f"  {at}\n" if at else "")+route+"\n  goal questing")
for s in range(6):
    out.append(f"bot Stopgora{L[s]}i human warrior fury 90\n  at 0 8457 -4624 48.4\n  goal none")
bl=re.findall(r'(?ms)^bot .*?(?=^bot |^party |\Z)',text); pa=re.findall(r'(?ms)^party .*?(?=^bot |^party |\Z)',text)
for p in pa[:7]:
    names=p.split('\n')[0][6:].split(',')
    out+= [b.rstrip() for b in bl if b.split()[1] in names]; out.append(p.rstrip())
print('\n\n'.join(out))
