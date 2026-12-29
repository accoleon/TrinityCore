#!/bin/bash
# read.sh <char> <label> [pet spell id,...]: the pet spells in the client's pet spell book, their cooldowns and the pet bar; appends to reads.txt
cd /home/accoleon/wowmidnight; S=i2090c; c=$1; l=$2; L=${3:-2649,16827,17253,49966,54049,61684,263934,94019,8875,19581,88680,34902,65220}
q() { tools/observe/observe $S wth eval $c "$1" --timeout 12 2>&1 | tail -1; }
q "L={$L} function B() local o={} for _,i in ipairs(L) do if C_SpellBook.IsSpellInSpellBook(i,1) then o[#o+1]=i end end return table.concat(o,' ') end return 1" >/dev/null
q "function C() local c={} for _,i in ipairs(L) do local d=C_Spell.GetSpellCooldown(i) if d and d.duration>1.6 then c[#c+1]=i..'/'..math.floor(d.startTime+d.duration-GetTime()) end end return table.concat(c,' ') end return 1" >/dev/null
q "function A() local a={} for i=1,10 do local n,_,_,_,_,_,s=GetPetActionInfo(i) local _,d=GetPetActionCooldown(i) a[i]=tostring(s or n)..(d and d>0 and '/'..math.floor(d) or '') end return table.concat(a,' ') end return 1" >/dev/null
echo "$(date -u +%H:%M:%SZ) $c $l $(q "return 'book',B(),'cooldowns',C(),'bar',A(),'pet',UnitCreatureFamily('pet') or 'none'")" | tee -a /home/accoleon/wowmidnight/stacks/active/$S/tree/docs/evidence/$S/reads.txt
