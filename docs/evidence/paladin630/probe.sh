# defs: loads the probe helpers into the client's Lua state (re-run after any relog)
. docs/evidence/paladin630/w.sh
defs(){
w 'F=function(...) local r={pcall(...)} return r[2] end IDS={26573,19750,853,62124,275779,53600,85673,31935,204019,375576,353367,76671,161800,20598} return 1'
w 'M1=function() return {str=F(UnitStat,"player",1),sta=F(UnitStat,"player",3),int=F(UnitStat,"player",4),hp=F(UnitHealthMax,"player"),crit=F(GetCritChance),haste=F(GetHaste),mast=F(GetMasteryEffect)} end return 1'
w 'M2=function() return {vers=F(GetCombatRatingBonus,29),versr=F(GetCombatRating,29),leech=F(GetLifesteal),leechr=F(GetCombatRating,17),sp=F(GetSpellBonusDamage,2),heal=F(GetSpellBonusHealing),ap=F(UnitAttackPower,"player")} end return 1'
w 'M3=function() return {as=F(UnitAttackSpeed,"player"),arm=F(UnitArmor,"player"),dodge=F(GetDodgeChance),parry=F(GetParryChance),block=F(GetBlockChance),critr=F(GetCombatRating,9),mastr=F(GetCombatRating,26)} end return 1'
w 'D=function() local t={} for _,i in ipairs(IDS) do local r={pcall(C_Spell.GetSpellDescription,i)} t[#t+1]={i,F(IsPlayerSpell,i),r[2]} end return t end return 1'
# item 629: GetSpellPowerCost returns every SpellPower row (one per spec aura); take the first row whose aura is held, not c[1]
w 'C=function(c) for _,x in ipairs(c or {}) do if x.hasRequiredAura or x.requiredAuraID==0 then return x.cost end end end return 1'
w 'H=function(i,c,q,h) return {i,C(c),q and q.duration,h and h.maxCharges,h and h.cooldownDuration} end return 1'
w 'G=function() local t={} for _,i in ipairs(IDS) do t[#t+1]=H(i,F(C_Spell.GetSpellPowerCost,i),F(C_Spell.GetSpellCooldown,i),F(C_Spell.GetSpellCharges,i)) end return t end return 1'
}
reads(){ # $1 = label
 for f in "{M1(),M2(),M3()}:stats" "D():desc" "G():cd"; do w "return ${f%%:*}" | tee docs/evidence/paladin630/raw/$1_${f##*:}.txt >/dev/null; done; }
