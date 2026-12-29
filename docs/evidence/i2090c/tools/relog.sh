#!/bin/bash
# relog.sh <char> <label> <pet spell name> [ids]: the client casts the pet spell, logs out to the character list and enters the world again
cd /home/accoleon/wowmidnight; S=i2090c; T=stacks/active/$S/tree/docs/evidence/$S/tools; c=$1; l=$2; n=$3
./client.sh $S type "/cast $n" >/dev/null; ./client.sh $S key Return >/dev/null; sleep 1
bash $T/read.sh $c "$l-cast" $4
[ -n "$AFTER" ] && { ./client.sh $S type "$AFTER" >/dev/null; ./client.sh $S key Return >/dev/null; }
./client.sh $S type "/logout" >/dev/null; ./client.sh $S key Return >/dev/null
tools/observe/observe $S wait --db "SELECT online=0 FROM characters WHERE name='$c'" --timeout 40 | tail -1
tools/observe/observe $S db "SELECT s.* FROM pet_spell_cooldown s JOIN character_pet p ON p.id=s.guid JOIN characters c ON c.guid=p.owner WHERE c.name='$c'"
sleep 3; ./client.sh $S key Return >/dev/null; tools/observe/observe $S wait --online $c --timeout 40 | tail -1; sleep 4
if tools/observe/observe $S wth get $c ping --timeout 12 >/dev/null; then a=ANSWERED; else a=FROZE; fi
rss=$(docker exec -i wow-$S-client sh -c 'ps -eo rss,comm | grep Wow.exe | sort -n | tail -1')
echo "$(date -u +%H:%M:%SZ) $c $l relog $a rssKB=$rss" | tee -a stacks/active/$S/tree/docs/evidence/$S/logins.txt
bash $T/read.sh $c $l $4; python3 $T/sent.py 1 | tee -a stacks/active/$S/tree/docs/evidence/$S/reads.txt
