from cl import *
init()
for i,s in enumerate((20271,184575,35395,383328,255937)): ev(f'C_Spell.PickupSpell({s}) PlaceAction({i+3}) ClearCursor() return 1')
ev('CameraZoomIn(18) return 1')
accept('Amarakk','Consequences'); time.sleep(1); accept('Amarakk','The Foundation'); time.sleep(8); print(obj(86855),obj(86851),chat())
S=[(-150,-1047,824.5),(-130,-1097,824.6),(-121,-1161,825.6),(-166,-1019,825.6),(-206.5,-976,861.5),(-226.6,-970,873.5),(-234,-984.6,874),(-200,-857,828.6),(-230,-827,826),(-280,-857,824.5),(-215,-805,825.8),(-340,-929,824.4)]
n=0
while not (obj(86855) or [True])[0] and n<20:
    go(*S[n%12]); time.sleep(.6); tar('Wounded Defender'); 
    if n==0: shot('b-defender')
    key('f'); time.sleep(3); print(obj(86855)); n+=1
Z=825.2
farm('Rift',[(-259,-840,Z),(-355,-915,Z),(-320,-900,Z),(-335,-915,Z),(-160,-1015,Z),(-178,-1050,824.8),(-158,-982,827.3),(-128,-828,827.5),(-259,-840,Z),(-355,-915,Z),(-160,-1015,Z),(-320,-900,Z)],86851)
print(chat()[-6:],obj(86851))
