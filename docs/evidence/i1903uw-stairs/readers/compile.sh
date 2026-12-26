#!/bin/bash
# compile.sh DIR: every SQL file of the guides in DIR into the slice's tree
cd /home/accoleon/wowmidnight; S=stacks/active/i1903uw/tree/sql/updates/characters/bots
DBC='docker exec wow-i1903uw-db mysql -uroot -ptrinitycore world -N -e'
for k in ":bots_2_data_bot_dungeon_guides" "--encounters:bots_2_data_bot_encounters" "--corridor:bots_2_data_bot_dungeon_corridor" "--burst:bots_2_data_bot_dungeon_burst" "--guard:bots_2_data_bot_dungeon_guard" "--strike:bots_2_data_bot_dungeon_strike"; do
  [ -n "$2" ] && [ "$2" != "${k%%:*}" ] && continue
  tools/dungeon-guide/compile_dungeon_guide.py --quiet ${k%%:*} --dir "$1" --db "$DBC" --engine stacks/active/i1903uw/tree/src/server/game/Bots/BotEncounter.cpp --write --out $S/${k##*:}.sql 2>&1 | grep -v 'warning: Using a password' | tail -4 &
done; wait
git -C stacks/active/i1903uw/tree diff --stat
