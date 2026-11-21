#!/bin/bash
cd /home/accoleon/wowmidnight; S=slice-i1104; O(){ tools/observe/observe $S "$@"; }
out=/tmp/rows.$1.txt; : > $out
grep -P '^\d+\t' /tmp/links.txt | while IFS=$'\t' read id map fx fy fz tx ty tz bi kind; do
  sx=$fx; sy=$fy; sz=$fz
  [ "$id" = 1 ] && { sx=-250; sy=2117.75; sz=81.3; }
  /tmp/chk.sh $map $sx $sy $sz >/dev/null 2>>$out || echo "row $id TELEPORT FAIL" >> $out
  k=walk; [ "$kind" = drop ] && k=drop
  O console "bots walkcheck Halsey $fx $fy $fz $tx $ty $tz $k" 2>&1 | grep '^walkcheck' | sed "s/^/row $id fwd: /" >> $out
  [ "$bi" = 1 ] && O console "bots walkcheck Halsey $tx $ty $tz $fx $fy $fz walk" 2>&1 | grep '^walkcheck' | sed "s/^/row $id rev: /" >> $out
done
echo DONE >> $out
