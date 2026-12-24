import subprocess,json,time,sys,re
R='/home/accoleon/wowmidnight/'
def run(*a): return subprocess.run(a,capture_output=True,text=True,cwd=R)
def ob(*a): return run(R+'tools/observe/observe','i2066a',*a).stdout
def ev(lua,who='Riftclib'):
    t=ob('wth','eval',who,lua)
    m=re.search(r'^\{.*\}$',t,re.M)
    if not m: print('EV?',t.strip()[-200:]); return None
    j=json.loads(m.group(0)); 
    if 'err' in j: print('ERR',j['err']); return None
    return (j.get('results') or [None])[0]
def cl(*a): return run(R+'client.sh','i2066a',*map(str,a))
def key(*k): cl('key',*k)
def tar(n): return ob('wth','do','Riftclib','target',n).strip().split('\n')[-1]
def btn(name,button='left'):
    """click the centre of the named frame"""
    r=ev(f'local f={name} if not f or not f:IsVisible() then return 0 end local x,y=f:GetCenter() local s=f:GetEffectiveScale() return {{x*s,y*s,f:IsEnabled() and 1 or 0,GetScreenHeight()*UIParent:GetEffectiveScale()}}')
    if not r: print('no',name); return False
    k=720/r[3]; x,y=round(r[0]*k),round(720-r[1]*k)
    cl('move',x,y); time.sleep(.3); cl('click',x,y,button); time.sleep(.8); print('click',name,x,y,'enabled',r[2]); return True
def shot(n): print(cl('shot','--name',n).stdout.strip().split('\n')[-1])
def pos(): return ev('return {UnitPosition("player")}')
def go(x,y,z,o=0): print(ob('console',f'bots teleport Riftclib {x} {y} {z}')[:0],end=''); 
def quests(): return ob('wth','get','Riftclib','questlog').strip().split('\n')[-1]
def chat(): return ev('WF:UnregisterEvent("UI_ERROR_MESSAGE") local r={} for i=math.max(1,#WTHX-14),#WTHX do local e=WTHX[i] r[#r+1]=format("%.1f %s %s: %s",e[1],e[2]:sub(9,30),tostring(e[4]),tostring(e[3]):sub(1,70)) end return r')
def talk(npc):
    print(tar(npc)); key('f'); time.sleep(1.5)
def st(): return ev('return {QuestFrame:IsShown(),GossipFrame:IsShown(),GetQuestID(),GetTitleText(),QuestFrameAcceptButton:IsVisible(),QuestFrameCompleteButton:IsVisible(),QuestFrameCompleteQuestButton:IsVisible()}')
def pick(title):
    ev(f'WB=nil if QuestFrameGreetingPanel:IsVisible() then for b in QuestFrameGreetingPanel.titleButtonPool:EnumerateActive() do if b:GetText():find("{title}",1,true) then WB=b end end end return 1')
    if ev('return WB and 1 or 0')!=1:
        ev(f'GossipFrame.GreetingPanel.ScrollBox:ForEachFrame(function(b) if b.GetText and (b:GetText() or ""):find("{title}",1,true) then WB=b end end) return 1')
    return btn('WB')
def accept(npc,title):
    talk(npc); s=st(); print(s)
    if s and not s[4]: pick(title); print(st())
    btn('QuestFrameAcceptButton')
def turnin(npc,title):
    talk(npc); s=st(); print(s)
    if s and not s[5] and not s[6]: pick(title); print(st())
    if (st() or [0]*7)[5]: btn('QuestFrameCompleteButton')
    print(st()); btn('QuestFrameCompleteQuestButton')
def go(x,y,z):
    cl('type',f'.go xyz {x} {y} {z} 2694'); 
    for _ in range(12):
        time.sleep(1); p=pos()
        if p and abs(p[0]-x)<4 and abs(p[1]-y)<4: return
    print('go failed',pos())
def obj(q):
    for e in json.loads(quests()):
        if e['questID']==q: return e['isComplete'],[(o['text']) for o in e['objectives']]
    return None
def fight(name,secs=60,melee=True,shotname=None,until=None):
    """target, face and close in with the interact key, press the bar keys until the target is dead"""
    t0=time.time(); n=0; tar(name)
    while time.time()-t0<secs:
        r=ev('return {UnitExists("target"),UnitIsDead("target"),UnitName("target") or "",UnitIsUnit("player","player") and UnitIsDeadOrGhost("player"),UnitAffectingCombat("player"),CheckInteractDistance("target",3)}')
        if not r: continue
        if r[3]: print('PLAYER DEAD'); return False
        if not r[0] or r[1] or (until and until()): return True
        key('f'); key(*'34567'); n+=1
        if shotname and n==3: shot(shotname)
    print('timeout',r); return False
def loot():
    for _ in range(3): key('f'); time.sleep(.9)
def farm(name,spots,q,stop=lambda:False):
    for x,y,z in spots:
        if stop() or (obj(q) or [True])[0]: return
        go(x,y,z); time.sleep(.5)
        if 'exists":true' not in tar(name): continue
        fight(name,45); time.sleep(.8); loot(); print(pos(),obj(q))
def init():
    ev('SetBinding("F","INTERACTTARGET") SetCVar("SoftTargetInteract",3) SetCVar("autoLootDefault",1) WTHX={} WF=WF or CreateFrame("Frame") return 1')
    ev('WF:SetScript("OnEvent",function(_,e,a,b) WTHX[#WTHX+1]={GetTime(),e,a,b} end) for _,e in ipairs{"CHAT_MSG_MONSTER_SAY","CHAT_MSG_MONSTER_YELL","CHAT_MSG_MONSTER_EMOTE"} do WF:RegisterEvent(e) end return 1')
    ev('for k,f in pairs(_G) do if type(k)=="string" and k:find("^W[Tt][Hh]") and type(f)=="table" and f.Hide and f.GetWidth and f:GetWidth()>700 then f:Hide() end end return 1')
    ev('if DamageMeter then DamageMeter:Hide() end return 1')
