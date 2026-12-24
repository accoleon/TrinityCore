from cl import *
init()
def tk(npc,title,acc=False):
    for _ in range(3):
        (accept if acc else turnin)(npc,title); time.sleep(1)
        q=quests(); 
        if (title in q)==acc: print('OK',title,'accepted' if acc else 'turned in'); return
        key('Escape')
go(-229,-1108,832.5); time.sleep(4)
tk('Orweyna','Consequences'); tk('Orweyna','The Foundation'); tk('Orweyna','Dampening',True)
tar('Diminished Alndust'); key('f'); time.sleep(5); print(obj(86856)); shot('b-dust'); time.sleep(3)
tk('Orweyna','Dampening'); tk('Orweyna','Descent',True); time.sleep(6)
go(-314,-1269,794.6); time.sleep(1); tar("Ward of the Shul'ka"); key('f'); time.sleep(4); print(obj(86857)); shot('b-ward1'); time.sleep(8)
go(-418,-1263,702); time.sleep(1); tar("Ward of the Shul'ka"); key('f'); time.sleep(4); print(obj(86857)); shot('b-ward2'); time.sleep(8)
go(-330,-1112,707.4); time.sleep(12); print(obj(86857)); shot('b-ward3'); time.sleep(22); print(chat())
go(-363,-1036,715.2); time.sleep(1); tk('Amarakk','Descent'); tk('Amarakk','The Madness',True); time.sleep(12); print(chat()[-3:])
go(-370,-976,715.5); time.sleep(1); shot('b-onhiea')
print(fight("On'hiea",120,until=lambda:(obj(86858) or [False])[0]),obj(86858)); time.sleep(1); shot('b-yield'); time.sleep(10); print(chat()[-4:])
go(-363,-1036,715.2); time.sleep(3); print(chat()[-1:]); tk('Amarakk','The Madness')
for t in ('Grinding','Herding'): tk('Amarakk',t,True)
print(ev('local r={} for i=1,GetNumAvailableQuests() do r[i]=GetAvailableTitle(i) end return r'))
print(quests())
