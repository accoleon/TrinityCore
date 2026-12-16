#!/bin/bash
# usage: ours.sh <bots-events.sqlite> <encounter ids comma> <spec id>   per ability k/s over the pull, hits, crit%, avg non-crit unknown
D=$1; IDS=$2; SPEC=$3
for n in ${IDS//,/ }; do
  dur=$(sqlite3 -readonly "$D" "select (ended_ms-opened_ms)/1000.0 from encounter where id=$n")
  echo "== pull $n (${dur}s) spec $SPEC"
  sqlite3 -readonly -separator '|' "$D" "select p.name, s.source_entry, s.spell, s.amount, printf('%.1f', s.amount/$dur/1000.0), s.hits, printf('%.0f', 100.0*s.crits/max(s.hits,1)), s.amount/max(s.hits,1) from encounter_spell s join encounter_player p on p.guid=s.guid and p.encounter=s.encounter where s.encounter=$n and p.spec=$SPEC and s.kind='damage' order by p.name, s.amount desc" | awk -F'|' '{printf "  %-14s %7s %8s %10d %6s k/s hits %4d crit %3s%% avg %d\n",$1,$2,$3,$4,$5,$6,$7,$8}'
  sqlite3 -readonly "$D" "select '  total '||p.name||' '||printf('%.1f', sum(s.amount)/$dur/1000.0)||' k/s' from encounter_spell s join encounter_player p on p.guid=s.guid and p.encounter=s.encounter where s.encounter=$n and p.spec=$SPEC and s.kind='damage' group by p.name"
done
