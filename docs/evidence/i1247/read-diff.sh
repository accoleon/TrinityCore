#!/bin/bash
# usage: read-diff.sh <difficultyID> ; fresh instance on that difficulty, reads Thornclaw Gatherer 241813 via .npc info (chat dump)
D=$1; S=slice-i1247
ev() { tools/observe/observe $S wth eval Rayna "$1" | grep -v '^req='; }
say() { ./client.sh $S type "$1" >/dev/null; ./client.sh $S key Return >/dev/null; }
w() { tools/observe/observe $S wait --for $1 >/dev/null; }
rev() { tools/observe/observe $S console 'revive Rayna' >/dev/null; }
zone() { for i in 1 2 3 4 5 6; do w 3; z=$(ev "return GetZoneText()"); echo "$z" | grep -q "$1" && return 0; done; echo "zone $1 not reached: $z"; return 1; }
rev; say '.cheat god on'; w 1
say '.go xyz -8949 -132 83 0'; zone Northshire || exit 1
ev "SetDungeonDifficultyID($D) return GetDungeonDifficultyID()"
say '.instance unbind all'; w 2
say '.go xyz 4347.09 -5012.51 103.947 2825'; zone Den || exit 1
ev "return GetInstanceInfo()"
rev; say '.cheat god on'; w 1
say '.npc add 241813'; w 2
ev "TargetNearestEnemy() return UnitExists('target')"
say '.npc info'; w 2
ev "local c=ChatFrame1 local l,t=0,{} for i=1,c:GetNumMessages() do local m=c:GetMessageInfo(i) if m then if m:find('NPC curr') then l=i t={} end if l>0 and m:find('^[ELCH][noe][tvna]') then t[#t+1]=m:sub(1,60) end end end return table.concat(t,'|')"
