#!/usr/bin/env bash
# Near-stalker scan from the GM-invisible watcher Mabel: every nameplate's npc id + spawn uid tail, health and
# what it targets, one WTH reply line per sample. Usage: stalker-scan.sh <slice> <samples> <gap_s> <out>
set -euo pipefail
S=$1; N=$2; GAP=$3; OUT=$4
cd /home/accoleon/wowmidnight
o() { tools/observe/observe "$S" "$@"; }
def='WS=function() local t={} for n=1,60 do local u="nameplate"..n if UnitExists(u) then local _,_,_,_,_,i,s=strsplit("-",UnitGUID(u)) t[#t+1]=i..s:sub(-4)..":"..UnitHealth(u)..":"..(UnitName(u.."target") or "-") end end return t end'
o console ".wth eval Mabel $def" | grep -q "wth req=" || { echo "def refused"; exit 1; }
for k in $(seq 1 "$N"); do
  out=$(o console '.wth eval Mabel return {t=date("%H:%M:%S"),p=WS()}')
  req=$(sed -n 's/.*wth req=\([0-9]*\) ->.*/\1/p' <<<"$out")
  [ -n "$req" ] || { echo "refused: $out" | tee -a "$OUT"; exit 1; }
  o wait --grep "WTH reply req=$req " --from boot --timeout 30 --lines 1 | grep 'WTH reply' | tee -a "$OUT"
  [ "$k" -lt "$N" ] && sleep "$GAP"
done
