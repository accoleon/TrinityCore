#!/bin/bash
# usage: summarize.sh <telemetry --ref txt>...
# Per pull: the kill time, the acceptance rows of "Damage taken by ability against the reference" (Eternal Venom 1290480,
# melee 1, Toxic Fumes 1294976, Stone Breaker 1310371), every other row flagged high (ratio over 1.33), and the boss cast
# timing rows of spells the reference also casts.
for f in "$@"; do
  echo "== $(basename "$f" .txt)"
  grep -E '^kill time' "$f"
  sed -n '/^Damage taken by ability against the reference/,/^total /p' "$f" | grep -E '^(1290480|1|1294976|1310371) ' | sed -E 's/ {2,}/  /g; s/\(review[^)]*\)//' | cut -c1-120
  sed -n '/^Damage taken by ability against the reference/,/^total /p' "$f" | grep -E '^[0-9]+ ' | grep -vE '^(1290480|1|1294976|1310371) ' | grep -E ' high' | grep -v 'ours only' | sed -E 's/ {2,}/  /g' | sed 's/^/  high: /' | cut -c1-120
  sed -n '/^Boss cast timing against the reference/,/^  /p' "$f" | grep -E '^[0-9]+ ' | awk '$0 !~ / 0  *high/' | grep -vE '^[0-9]+ +[A-Za-z: ]+ +[0-9]+ +0 ' | sed -E 's/ {2,}/  /g' | sed 's/^/  cast: /'
done
