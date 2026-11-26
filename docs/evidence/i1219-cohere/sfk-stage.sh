#!/usr/bin/env bash
# Shadowfang Keep spot check (item 1219): five level-20 bots (Protection Warrior, Holy Paladin, 3 Frost Mages), created in
# guid order tank / healer / damage, staged and leveled; the finder queues them for Shadowfang Keep (LFGDungeons 8) beside
# the Den parties (Bot.Dungeon.DungeonId = 3051,8).
D=$(dirname "$0"); C=$D/con.sh
$C "bots create Sftank 1 1 0" "bots create Sfheal 1 2 1" "bots create Sfmagea 1 8 0" "bots create Sfmageb 1 8 1" "bots create Sfmagec 1 8 0"
for b in Sftank Sfheal Sfmagea Sfmageb Sfmagec; do $C "bots mode $b staged" "bots goal $b none" "character level $b 20"; done
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1219-cohere wait --for 5 >/dev/null; cd - >/dev/null
$C "bots spec Sftank 73" "bots spec Sfheal 65" "bots spec Sfmagea 64" "bots spec Sfmageb 64" "bots spec Sfmagec 64"
