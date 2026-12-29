#!/bin/bash
# bar.sh <char> <label>: the possess, vehicle and pet bars of the client and the last SMSG_PET_SPELLS_MESSAGE; appends to reads.txt
cd /home/accoleon/wowmidnight; S=i2090c; T=stacks/active/$S/tree/docs/evidence/$S
r=$(tools/observe/observe $S wth eval $1 "local o={} for _,p in ipairs{GetVehicleBarIndex(),GetOverrideBarIndex()} do for i=1,8 do local t,s=GetActionInfo((p-1)*12+i) if s then o[#o+1]=p..'.'..i..'='..s end end end return UnitName('pet'),table.concat(o,' ')" --timeout 12 2>&1 | tail -1)
f=$(tools/observe/observe $S wth eval $1 "return 'possess',IsPossessBarVisible(),'vehicle',HasVehicleActionBar(),UnitInVehicle('player')" --timeout 12 2>&1 | tail -1)
{ echo "$(date -u +%H:%M:%SZ) $1 $2 $r $f"; python3 $T/tools/sent.py 1; } | tee -a $T/reads.txt
