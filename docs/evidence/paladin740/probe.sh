# item 740 probe (from item 630's probe.sh): defs loads the helpers into the client's Lua state (re-run after any relog)
# run from the slice tree: . docs/evidence/paladin740/probe.sh; defs; m2 <label>
. docs/evidence/paladin740/w.sh
defs(){
w 'F=function(...) local r={pcall(...)} return r[2] end return 1'
w 'M2=function() return {sp=F(GetSpellBonusDamage,2),heal=F(GetSpellBonusHealing),ap=F(UnitAttackPower,"player"),mh=F(GetInventoryItemID,"player",16),spec=F(GetSpecialization)} end return 1'
}
m2(){ w 'return M2()' | tee docs/evidence/paladin740/raw/$1_m2.txt; }
