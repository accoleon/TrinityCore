#!/usr/bin/env bash
# Phase B staging: all 45 bots online, nine finder parties at once (slice bots.conf Bot.AutoLogin.Max = 45,
# Bot.Dungeon.PartiesPerDungeon = 9, QueueWithoutPlayer stays 0 until every bot is out of the instance and group).
set -e
cd /home/accoleon/wowmidnight
C=stacks/active/slice-i1234/configs/bots.d/bots.conf
sed -i 's/^Bot.AutoLogin.Max = .*/Bot.AutoLogin.Max = 45/; s/^Bot.Dungeon.PartiesPerDungeon = .*/Bot.Dungeon.PartiesPerDungeon = 9/; s/^Bot.Dungeon.QueueWithoutPlayer = .*/Bot.Dungeon.QueueWithoutPlayer = 0/' $C
grep -nE "^Bot.AutoLogin.(Min|Max) |^Bot.Dungeon.(PartiesPerDungeon|QueueWithoutPlayer) " $C
tools/observe/observe slice-i1234 console "reload config"
. stacks/active/slice-i1234/tree/docs/evidence/i1234/parties.sh
./stack.sh party slice-i1234 $(echo $ALL | tr ' ' ,)
