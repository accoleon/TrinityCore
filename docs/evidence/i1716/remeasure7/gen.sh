#!/bin/bash
# usage: gen.sh (run from the repo root) - telemetry outputs of the eight counted copies
set -e
S=stacks/active/i1716m8; R=$S/tree/docs/evidence/i1716/remeasure7; DB=$S/logs/worldserver/bots-events.sqlite
REPREF=trinitycore/docs/evidence/i1716/devourer-dr4/nekzali-the-soulcoiler-aZvACfgMB32thFwY-7.json
QD='Qd8PDF6ZC7MtLWXG#22'; YR='YrXcwT3CxzbGtPQg#1'
# lab enc ref stage
while read lab enc ref stage; do
  tools/telemetry/telemetry i1716m8 encounter $enc --ref "$ref" --players --stage $R/$stage > $R/$lab-ref-players.txt
  tools/telemetry/telemetry i1716m8 encounter $enc --ref "$ref" --players --stage $R/$stage --json > $R/$lab-ref-players.json
  tools/telemetry/telemetry i1716m8 encounter $enc --wcl --difficulty raid-finder > $R/$lab-wcl.txt
  tools/telemetry/telemetry i1716m8 encounter $enc --wcl --difficulty raid-finder --json > $R/$lab-wcl.json
  if [ "$ref" = "$QD" ]; then
    tools/telemetry/telemetry i1716m8 encounter $enc --ref $REPREF --players --stage $R/$stage > $R/$lab-rep-ref-players.txt
  fi
  if [ "$ref" = "$QD" ]; then RJ=docs/reference/wcl/3470-raid-finder-nekzali-Qd8PDF6ZC7MtLWXG-22.json; else RJ=docs/reference/wcl/3470-raid-finder-nekzali.json; fi
  python3 -I $R/rawheal.py $DB $enc $RJ $R/$lab-ref-players.txt $R/$lab-rawheal.json
done <<L
c-x-a 3 $QD cx.stage
c-x-b 6 $QD cx-s.stage
c-y-a 2 $QD cy.stage
c-y-b 9 $QD cy-w.stage
d-p-a 1 $YR p.stage
d-p-b 8 $YR p-u.stage
d-q-a 4 $YR q.stage
d-q-b 5 $YR q-v.stage
L
