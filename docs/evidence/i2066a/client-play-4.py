# The end of 86862: a right click on the Greater Alndust on the floor of the cave, then the turn-in at Amarakk.
from cl import *
init()
go(-361,-1356,671.6); time.sleep(2)
cl('move',720,430); time.sleep(.6); cl('click',720,430,'right'); time.sleep(4.5); print(obj(86862))
go(-343,-1198,700.4); time.sleep(2); turnin('Amarakk','The Greater'); time.sleep(5); print(chat()[-3:],quests()[:300])
