#!/bin/bash
# reads Thornclaw Gatherer 241813 in the current instance via .npc info (chat dump)
S=slice-i1247
ev() { tools/observe/observe $S wth eval Rayna "$1" | grep -v '^req='; }
say() { ./client.sh $S key Escape >/dev/null; ./client.sh $S key Escape >/dev/null; ./client.sh $S type "$1" >/dev/null; ./client.sh $S key Return >/dev/null; }
w() { tools/observe/observe $S wait --for $1 >/dev/null; }
tools/observe/observe $S console 'revive Rayna' >/dev/null; say '.cheat god on'; w 1
ev "return GetInstanceInfo()"
say '.npc add 241813'; w 2
ev "TargetNearestEnemy() return UnitExists('target')"
say '.npc info'; w 2
ev "local c,l,t=ChatFrame1,0,{} for i=1,c:GetNumMessages() do local m=c:GetMessageInfo(i) if m then if m:find('NPC cu') then l=i t={} end if l>0 and m:find('^[ELCH][noe][tvna]') then t[#t+1]=m:sub(1,55) end end end return table.concat(t,'|')"
