"""Every defensive, external, self heal and group cooldown a member of the logs or of our parties has: button -> name, buffs it puts up, kind, share taken off, the
schools or kind of hit it bears on, seconds it stands, recovery seconds. The share is one number for both sides, so a press is measured by what landed under it."""
D={}
def d(i,n,k,s,on,du,cd,au=None,heal=()): D[i]=dict(n=n,k=k,s=s,on=on,du=du,cd=cd,au=set(au or [i]),heal=set(heal) or {i})
A,M,AREA,MEL='all','magic','area','melee'
d(118038,'Die by the Sword','own',.30,A,8,85); d(23920,'Spell Reflection','own',.20,M,5,20); d(202168,'Impending Victory','heal',0,A,0,25,heal=[202166,202168])
d(97462,'Rallying Cry','group',.09,A,13,180,[97463]); d(1966,'Feint','own',.40,AREA,6,15); d(31224,'Cloak of Shadows','immune',1,M,5,85); d(5277,'Evasion','own',.20,A,10,110)
d(185311,'Crimson Vial','heal',0,A,4,30); d(108271,'Astral Shift','own',.40,A,12,90); d(498,'Divine Protection','own',.20,A,8,42); d(642,'Divine Shield','immune',1,A,8,210)
d(633,'Lay on Hands','ext',0,A,0,420,[633,471195],heal=[633,471195]); d(471195,'Lay on Hands','ext',0,A,0,420,[633,471195],heal=[633,471195])
d(22812,'Barkskin','own',.30,A,12,34); d(61336,'Survival Instincts','own',.60,A,6,120,[50322,61336]); d(22842,'Frenzied Regeneration','heal',0,A,3,24)
d(235450,'Prismatic Barrier','absorb',0,A,60,25); d(55342,'Mirror Image','own',.20,A,15,120); d(342245,'Alter Time','keep',0,A,10,50,[342246]); d(414658,'Ice Cold','own',.70,A,6,180)
d(45438,'Ice Block','immune',1,A,10,180); d(110959,'Greater Invisibility','own',.60,A,3,120,[110960,113862]); d(19236,'Desperate Prayer','heal',.20,A,10,70); d(586,'Fade','own',.10,A,10,20)
d(47585,'Dispersion','own',.75,A,6,90); d(15286,'Vampiric Embrace','group',0,A,12,75,heal=[15290]); d(48707,'Anti-Magic Shell','absorb',0,M,7,30); d(48792,'Icebound Fortitude','own',.30,A,8,110)
d(51052,'Anti-Magic Zone','group',.15,M,6,120,[145629]); d(31821,'Aura Mastery','group',.093,A,8,160); d(64843,'Divine Hymn','group',.04,A,5,180,heal=[64844]); d(200183,'Apotheosis','groupheal',0,A,20,110)
d(6940,'Blessing of Sacrifice','ext',.30,A,12,60); d(1022,'Blessing of Protection','ext',1,'phys',10,240); d(204018,'Blessing of Spellwarding','ext',1,M,10,180); d(47788,'Guardian Spirit','ext',.0,A,10,60)
d(33206,'Pain Suppression','ext',.40,A,8,120); d(102342,'Ironbark','ext',.20,A,12,60); d(104773,'Unending Resolve','own',.25,A,8,140); d(108416,'Dark Pact','absorb',0,A,20,45)
d(452930,'Demonic Healthstone','item',0,A,0,60); d(6262,'Healthstone','item',0,A,0,600); d(1295247,'Silvermoon Health Potion','item',0,A,0,300); d(115203,'Fortifying Brew','own',.32,A,15,115,[120954])
d(322101,'Expel Harm','heal',0,A,0,15,[322101],[322101]); d(1241059,'Celestial Infusion','absorb',0,A,16,45); d(108280,'Healing Tide Totem','group',0,A,10,120,heal=[114942])
d(98008,'Spirit Link Totem','group',.15,A,6,160,[325174,98007]); d(198103,'Earth Elemental','own',.13,A,30,180,[381755]); d(264735,'Survival of the Fittest','own',.30,A,6,80)
d(109304,'Exhilaration','heal',0,A,0,100); d(186265,'Aspect of the Turtle','own',.30,A,8,140); d(53480,'Roar of Sacrifice','ext',.2,A,12,60); d(31850,'Ardent Defender','own',.20,A,8,80)
d(212641,'Guardian of Ancient Kings','own',.50,A,8,160,[86659,212641]); d(86659,'Guardian of Ancient Kings','own',.50,A,8,160,[86659,212641]); d(55233,'Vampiric Blood','own',.23,A,10,70); d(49028,'Dancing Rune Weapon','own',.35,MEL,8,60)
d(114052,'Ascendance','groupheal',0,A,15,120); d(132578,'Invoke Niuzao','own',.0,A,25,120)
