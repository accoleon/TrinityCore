#!/usr/bin/env bash
# Phase B staging: all 15 bots online, three finder parties at once (slice bots.conf Bot.AutoLogin.Max = 15,
# Bot.Dungeon.PartiesPerDungeon = 3, QueueWithoutPlayer stays 0 until every bot is out of the instance and group).
set -e
cd /home/accoleon/wowmidnight
C=stacks/active/slice-i1219-cohere/configs/bots.d/bots.conf
sed -i 's/^Bot.AutoLogin.Max = .*/Bot.AutoLogin.Max = 15/; s/^Bot.Dungeon.PartiesPerDungeon = .*/Bot.Dungeon.PartiesPerDungeon = 3/; s/^Bot.Dungeon.QueueWithoutPlayer = .*/Bot.Dungeon.QueueWithoutPlayer = 0/' $C
grep -nE "^Bot.AutoLogin.(Min|Max) |^Bot.Dungeon.(PartiesPerDungeon|QueueWithoutPlayer) " $C
tools/observe/observe slice-i1219-cohere console "reload config"
. stacks/active/slice-i1219-cohere/tree/docs/evidence/i1219-cohere/parties.sh
./stack.sh party slice-i1219-cohere $(echo $ALL | tr ' ' ,)
