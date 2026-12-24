from cl import *
for _ in range(20):
    if ev('return C_Spell and SetBinding and 1 or 0')==1: break
    time.sleep(3)
time.sleep(3); init()
def tk(npc,title,acc=False):
    for _ in range(3):
        (accept if acc else turnin)(npc,title); time.sleep(1)
        if (title in quests())==acc: print('OK',title,'accepted' if acc else 'turned in'); return
        key('Escape')
    print('FAILED',title)
CAMP=(-343,-1198,700.6)
if obj(86860) is None:
    go(*CAMP); time.sleep(1); tk('Amarakk','Before They Grow',True)
W=[((-457,-1224,696.2),0),((-400,-1162,698.6),1),((-463,-1154,697),2)]
for (x,y,z),i in (W if not (obj(86861) or [True])[0] else []):
    go(x,y,z); time.sleep(1); tar("Ward of the Shul'ka"); key('f'); time.sleep(5); print('ward',obj(86861)); shot(f'c-ward{i}')
M=[(-597.6,-1366,697),(-526.9,-1191.8,701.4),(-572.3,-1252.4,698.3),(-521.9,-1366,700.4),(-617.8,-1282.7,698.3),(-496.6,-1297.8,697.3),(-471.4,-1335.7,701.7),(-658.2,-1335.7,700)]
for m in M:
    if (obj(86859) or [True])[0]: break
    go(*m); time.sleep(1.5); key('f'); time.sleep(4); print('mush',obj(86859)); shot('c-mush')
# the quest item is used once on a creature of the rift, then the kills fill the bar
for x,y,z,n in [(-441.1, -1191.8, 697.1, 'Decaying Essence'),(-441.1, -1176.6, 697.0, 'Aln Mites'),(-380.5, -1100.9, 696.3, 'Rift Shade'),(-451.2, -1131.2, 696.3, 'Coalesced Spirit'),(-471.4, -1222.1, 696.3, 'Coalesced Spirit'),(-481.5, -1252.3, 696.5, 'Coalesced Spirit'),(-491.6, -1282.7, 697.3, 'Rift Shade'),(-521.9, -1282.7, 696.3, 'Decaying Essence'),(-532, -1282.7, 696.3, 'Decaying Essence'),(-501.7, -1312.9, 697.1, 'Decaying Essence'),(-501.7, -1343.2, 696.8, 'Rift Shade'),(-552.1, -1343.2, 696.3, 'Coalesced Spirit'),(-602.6, -1328.1, 696.3, 'Decaying Essence'),(-632.9, -1328.1, 698.8, 'Coalesced Spirit'),(-542, -1403.8, 705.9, 'Decaying Essence'),(-542, -1419, 710.6, 'Rift Shade'),(-542, -1176.6, 696.6, 'Decaying Essence')]*2:
    o=obj(86860)
    if not o or o[0]: break
    go(x,y,z); time.sleep(.6)
    if 'exists":true' not in tar(n): continue
    if o[1] and o[1][0].startswith('0/1'): cl('type','/use item:239131'); time.sleep(3); shot('c-item'); print('item',obj(86860))
    fight(n,50,shotname='c-fight'); time.sleep(.7); print(n,obj(86860))
go(*CAMP); time.sleep(2)
for t in ('Grinding','Herding','Before They'): tk('Amarakk',t)
tk('Amarakk','The Greater',True); time.sleep(8); print(chat()[-5:]); shot('c-companions')
go(-363.3,-1335.5,671.7); time.sleep(1); shot('c-lured'); print(fight('Lured Manifestation',150,shotname='c-lured-fight'),obj(86862)); time.sleep(4); print(chat()[-4:])
go(-361,-1356,671.5); time.sleep(1.5); key('f'); time.sleep(5); shot('c-alndust'); print(obj(86862))
go(*CAMP); time.sleep(2); tk('Amarakk','The Greater'); time.sleep(6); print(chat()[-4:]); shot('c-end')
print(quests())
