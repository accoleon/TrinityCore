#!/usr/bin/env bash
# item 255 — bounded threat-block A/B (native vs voidspark tank), Stormwind Stockade (LFG 12, map 34).
#
# User decision 2026-10-03: the full-run dealt/taken block needs EndRun, which the native arm does
# not reach inside budget (post-guide-end stall; Bot.Dungeon.CompletionGraceSeconds=300). So each
# run is a 150 s window from `pull 1 of the run` (the ARM-RECIPE window) and the metric is the
# `combatmetrics threat:` blocks (absolute per-bot threat, every 15 s) plus the run counters.
# dealt/taken are quoted when a run happens to end in-window.
#
# A run is valid with >= MIN_SNAPS threat blocks and >= MIN_PULLS pulls; the report recomputes
# validity from the table, not from the write-time column.
#
# usage: FRESH=1 ./run_ab.sh [A1 B1 A2 B2 A3 B3]
set -u
SLICE=strategy255
ROOT=/home/accoleon/wowmidnight
STACK="$ROOT/stacks/active/$SLICE"
BOTS_LOG="$STACK/logs/worldserver/Bots.log"
TREE="$STACK/tree"
EV="$TREE/docs/evidence/255-strategy-ab"
RUNS_DIR="$EV/runs"; TSV="$EV/runs.tsv"
WIN="${WIN:-150}"          # analysis window, seconds, from `pull 1 of the run`
BOOT_WAIT="${BOOT_WAIT:-300}"
FRESH="${FRESH:-0}"
START_TS=$(date +%s)
PARTY="6 11 24 27 31"
declare -A TANKNAME=( [6]=Trailbot [11]=Hadrian [24]=Kuthbert [27]=Thibault [31]=Jeremiah )

sql() { "$ROOT/stack.sh" db "$SLICE" "USE characters; $1" >/dev/null 2>&1 || { echo "!! SQL FAILED: $1"; return 1; }; }
to_arm() { case "$1" in A*) echo native ;; *) echo voidspark ;; esac; }

if [ "$FRESH" = 1 ]; then rm -rf "$RUNS_DIR" "$TSV"; fi
mkdir -p "$RUNS_DIR"
[ -f "$TSV" ] || printf 'run\tarm\twindow_s\tpulls\tkills\tdeaths\twipes\tthreat_snaps\ttank_holder_share\ttank_threat_share\ttank_threat_total\tparty_threat_total\ttank_dealt\ttank_taken\tvalid\n' > "$TSV"

run_one() {
  local id="$1" arm dir raw W t prev startln endln
  arm=$(to_arm "$id"); dir="$RUNS_DIR/$id"; mkdir -p "$dir"; raw="$dir/raw.txt"; W="$dir/window.log"
  echo "=== run $id ($arm) ==="

  timeout 120 docker stop -t 30 "wow-$SLICE-worldserver" >/dev/null 2>&1
  # roster: exactly the recipe party (the auto-login pool had replaced it with fresh level-1 bots)
  sql "UPDATE character_bot_roster SET enabled=0; UPDATE character_bot_roster SET enabled=1 WHERE guid IN (6,11,24,27,31);"
  sql "DELETE FROM lfg_data; DELETE FROM \`groups\`; DELETE FROM group_member;"
  sql "UPDATE characters SET level=30, xp=0 WHERE guid=6;  UPDATE characters SET level=28, xp=0 WHERE guid=11; UPDATE characters SET level=26, xp=0 WHERE guid=24; UPDATE characters SET level=26, xp=0 WHERE guid=27; UPDATE characters SET level=28, xp=0 WHERE guid=31;"
  if [ "$arm" = native ]; then sql "DELETE FROM character_bot_rotation WHERE guid=6;"
  else sql "INSERT INTO character_bot_rotation (guid,spec_id,strategy) VALUES (6,0,'voidspark') ON DUPLICATE KEY UPDATE strategy='voidspark';"; fi

  prev=$(wc -l < "$BOTS_LOG" 2>/dev/null || echo 0)
  docker start "wow-$SLICE-worldserver" >/dev/null
  # wait out the appender truncation, then the first pull of the run
  t=0; while [ "$t" -lt 40 ] && [ "$prev" -gt 0 ] && [ "$(wc -l < "$BOTS_LOG" 2>/dev/null || echo 0)" -ge "$prev" ]; do sleep 1; t=$((t+1)); done
  t=0; while [ "$t" -lt "$BOOT_WAIT" ]; do grep -q 'pull 1 of the run' "$BOTS_LOG" 2>/dev/null && break; sleep 5; t=$((t+5)); done
  # the window: 150 s, or the run's own end if it comes first
  t=0; while [ "$t" -lt "$WIN" ]; do grep -q 'instance run:' "$BOTS_LOG" 2>/dev/null && break; sleep 5; t=$((t+5)); done

  startln=$(grep -n 'pull 1 of the run' "$BOTS_LOG" | head -1 | cut -d: -f1)
  endln=$(wc -l < "$BOTS_LOG")
  if [ -n "${startln:-}" ]; then sed -n "${startln},${endln}p" "$BOTS_LOG" > "$W"; else cp "$BOTS_LOG" "$W"; fi

  local pulls kills deaths wipes snaps tank_hold tank_thr party_thr tank_dealt tank_taken valid
  pulls=$(grep -cE 'pull [0-9]+ of the run' "$W"); kills=$(grep -cE 'kill [0-9]+ of the run' "$W")
  deaths=$(grep -cE 'death [0-9]+ of the run' "$W"); wipes=$(grep -cE 'wipe [0-9]+ of the run' "$W")
  snaps=$(grep -c 'combatmetrics threat:' "$W")
  # the block's own form: `... holder 'Trailbot' (guid 6) [native]; totals: ...`
  tank_hold=$(grep -c "holder 'Trailbot' (guid 6)" "$W")
  # absolute threat: sum the number that follows each bot's `'Name' (guid N) [strategy] ` on every block
  tank_thr=$(grep -oP "'Trailbot' \(guid 6\) \[[a-z]+\] \K[0-9.]+" "$W" | awk '{s+=$1} END{print s+0}')
  party_thr=$(grep -oP "\(guid [0-9]+\) \[[a-z]+\] \K[0-9.]+" "$W" | awk '{s+=$1} END{print s+0}')
  local ths thshr
  ths=$(awk -v a="$tank_thr" -v b="$party_thr" 'BEGIN{if(b>0)printf "%.3f",a/b; else print "NA"}')
  thshr=$(awk -v a="$tank_hold" -v b="$snaps" 'BEGIN{if(b>0)printf "%.3f",a/b; else print "NA"}')
  tank_dealt=$(grep -m1 "combatmetrics bot: 'Trailbot'" "$W" | grep -oP 'dealt \K[0-9]+' | head -1)
  tank_taken=$(grep -m1 "combatmetrics bot: 'Trailbot'" "$W" | grep -oP 'taken \K[0-9]+' | head -1)
  # a run is valid only with a real threat sample and more than a single pull
  if [ "$snaps" -ge "${MIN_SNAPS:-15}" ] && [ "$pulls" -ge "${MIN_PULLS:-2}" ]; then valid=yes; else valid=no; fi

  {
    echo "# run $id ($arm) — window: Bots.log ${startln:-?}..${endln} (first 'pull 1' + ${WIN}s; waited ${t}s)"
    echo "# commands: docker stop/start wow-$SLICE-worldserver; stack.sh db $SLICE 'USE characters; ...' (LFG reset + level clamp + strategy row)"
    echo "#   arm $arm -> character_bot_rotation guid 6 = $([ "$arm" = native ] && echo '(no row)' || echo voidspark)"
    echo
    echo "## run registration"
    grep -E "is in a dungeon run|queued for dungeon 12" "$W" | head -12
    echo "## counts (window)"
    printf 'pull=%s kill=%s death=%s wipe=%s threat_blocks=%s\n' "$pulls" "$kills" "$deaths" "$wipes" "$snaps"
    echo "## threat holder census"; grep -o "holder '[A-Za-z]*' (guid [0-9]*)" "$W" | sort | uniq -c
    echo "## strategy tag census"; grep -o '\[[a-z]*\]' "$W" | sort | uniq -c
    echo "## threat math"
    printf 'tank_holder_share=%s (%s/%s)  tank_threat_share=%s (%s/%s)\n' "$thshr" "$tank_hold" "$snaps" "$ths" "$tank_thr" "$party_thr"
    [ -n "${tank_dealt:-}" ] && printf 'tank dealt=%s taken=%s (run ended in-window)\n' "$tank_dealt" "$tank_taken"
    echo "## first 6 + last 6 threat blocks"
    grep 'combatmetrics threat:' "$W" | head -6
    echo "..."
    grep 'combatmetrics threat:' "$W" | tail -6
  } > "$raw"

  printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' \
    "$id" "$arm" "$WIN" "$pulls" "$kills" "$deaths" "$wipes" "$snaps" "$thshr" "$ths" "$tank_thr" "$party_thr" \
    "${tank_dealt:-NA}" "${tank_taken:-NA}" "$valid" >> "$TSV"

  echo "--- run $id ($arm): valid=$valid pulls=$pulls kills=$kills deaths=$deaths snaps=$snaps tank_holder_share=$thshr tank_threat_share=$ths tank_threat=$tank_thr party_threat=$party_thr"
  git -C "$TREE" add docs/evidence/255-strategy-ab >/dev/null 2>&1
  git -C "$TREE" commit -q -m "item 255: run $id ($arm)" >/dev/null 2>&1 && echo "committed $id"
}

med() { grep -vE '^(NA|-|)$' | sort -g | awk '{a[NR]=$1}END{if(NR==0)print "NA";else if(NR%2)printf "%s",a[(NR+1)/2];else printf "%.3f",(a[NR/2]+a[NR/2+1])/2}'; }

finalize() {
  local m col a b ma mb num
  {
    echo "# Item 255 — the tank strategy A/B on measured threat (native vs voidspark)"
    echo
    echo "Slice \`strategy255\`, branch \`slice/strategy255\`. Stormwind Stockade (LFG dungeon 12, map 34)."
    echo "Party: Trailbot W30 (Tank, guid 6), Hadrian P28 (Healer), Kuthbert W26, Thibault W26, Jeremiah W28; Chromie \`cata\`."
    echo "Instrument: the item-221 logger, \`Bot.Debug.CombatMetrics = 1\`."
    echo "Window: **${WIN} s from the run's own \`pull 1 of the run\` line** (the ARM-RECIPE window) — because the"
    echo "native arm does not reach \`EndRun\` in budget (post-guide-end stall; the run summary needs"
    echo "\`Bot.Dungeon.CompletionGraceSeconds=300\` past the guide end or a party exit)."
    echo "Metric: the 15 s \`combatmetrics threat:\` blocks — absolute per-bot threat, so both the holder share"
    echo "and the tank's share of the party's absolute threat are measured."
    echo
    echo "## Per-run"
    echo "| run | arm | valid | pulls | kills | deaths | wipes | snaps | tank holder share | tank threat share | tank threat | party threat |"
    echo "|---|---|---|---|---|---|---|---|---|---|---|---|"
    awk -F'\t' -v ms="${MIN_SNAPS:-15}" -v mp="${MIN_PULLS:-2}" 'NR>1{v=(($8+0>=ms)&&($4+0>=mp))?"yes":"no"; printf "| %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s |\n",$1,$2,v,$4,$5,$6,$7,$8,$9,$10,$11,$12}' "$TSV"
    echo
    echo "## Verdicts per metric (median over valid runs per arm)"
    echo "| metric | native | voidspark | verdict |"
    echo "|---|---|---|---|"
    for m in "pulls:4" "kills:5" "deaths:6" "wipes:7" "threat_snaps:8" "tank_holder_share:9" "tank_threat_share:10" "tank_threat_total:11" "party_threat_total:12"; do
      col="${m##*:}"; local name="${m%%:*}"
      a=$(awk -F'\t' -v c="$col" -v ms="${MIN_SNAPS:-15}" -v mp="${MIN_PULLS:-2}" 'NR>1 && $2=="native" && $8+0>=ms && $4+0>=mp{print $c}' "$TSV")
      b=$(awk -F'\t' -v c="$col" -v ms="${MIN_SNAPS:-15}" -v mp="${MIN_PULLS:-2}" 'NR>1 && $2=="voidspark" && $8+0>=ms && $4+0>=mp{print $c}' "$TSV")
      ma=$(echo "$a" | med); mb=$(echo "$b" | med)
      local v="n/a"
      if [ "$ma" != NA ] && [ "$mb" != NA ]; then num=$(awk -v x="$ma" -v y="$mb" 'BEGIN{printf "%+.1f%%", (x>0)?(y-x)/x*100:0}'); v="voidspark $num vs native"; fi
      echo "| $name | $ma | $mb | $v |"
    done
    echo
    echo "n valid native = $(awk -F'\t' -v ms="${MIN_SNAPS:-15}" -v mp="${MIN_PULLS:-2}" 'NR>1&&$2=="native"&&$8+0>=ms&&$4+0>=mp' "$TSV" | wc -l); n valid voidspark = $(awk -F'\t' -v ms="${MIN_SNAPS:-15}" -v mp="${MIN_PULLS:-2}" 'NR>1&&$2=="voidspark"&&$8+0>=ms&&$4+0>=mp' "$TSV" | wc -l)."
    echo "Per-run raw windows: \`runs/<id>/raw.txt\` (holder census + verbatim threat blocks)."
  } > "$EV/EVIDENCE.md"
  git -C "$TREE" add docs/evidence/255-strategy-ab >/dev/null 2>&1
  git -C "$TREE" commit -q -m "item 255: evidence (bounded threat-block A/B, per-metric verdicts)" >/dev/null 2>&1 && echo "committed EVIDENCE.md"
}

for r in ${*:-A1 B1 A2 B2 A3 B3}; do run_one "$r"; done
finalize
echo "DONE"
