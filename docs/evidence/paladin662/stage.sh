# usage (repo root): bash .../stage.sh <stacks> <ready spell|0> ; Andra is kicked, her stored 433674 row is cloned at <stacks>
# (a direct INSERT of an infinite-duration row was dropped at load; cloning a saved row via UPDATE survives), a ready aura
# (427441 Ret / 1246643 Prot, 600 s) is inserted when asked, and Andra re-enters. Needs one saved 433674 row (template).
O=tools/observe/observe; SL=slice-paladin662
$O $SL console 'kick Andra' >/dev/null; sleep 3
$O $SL db "DELETE FROM character_aura WHERE guid=4 AND spell IN (433732,427441,1246643)"
$O $SL db "UPDATE character_aura SET stackCount=$1 WHERE guid=4 AND spell=433674"
[ "$2" != 0 ] && $O $SL db "INSERT INTO character_aura SELECT guid,casterGuid,itemGuid,$2,effectMask,recalculateMask,difficulty,1,600000,600000,0,castItemId,castItemLevel FROM character_aura WHERE guid=4 AND spell=433674"
./client.sh $SL enter-world 2>&1 | grep -E "in world|error"
