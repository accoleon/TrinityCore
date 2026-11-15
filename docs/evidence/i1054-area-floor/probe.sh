#!/bin/bash
# probe.sh BOT x y z...  : place BOT at (x,y,z) and print one line: requested, actual, terrain area, bot area, vmap, floor below, navmesh z
BOT=$1; shift
cd /home/accoleon/wowmidnight
while read -r x y z; do
  [ -z "$x" ] && continue
  tools/observe/observe slice-i1054 console "bots place $BOT 0 $x $y $z" >/tmp/i1054/place.out 2>&1
  out=$(tools/observe/observe slice-i1054 console "bots position $BOT" 2>&1)
  pos=$(echo "$out" | sed -n 's/.*online at (\([^)]*\)).*/\1/p')
  ta=$(echo "$out" | sed -n 's/.*terrain area \([0-9]*\).*/\1/p')
  ba=$(echo "$out" | sed -n 's/.*bot area \([0-9]*\).*/\1/p')
  vm=$(echo "$out" | sed -n 's/.*ground: vmap \([-0-9.]*\), no-vmap \([-0-9.]*\).*/vmap=\1 grid=\2/p')
  fb=$(echo "$out" | sed -n 's/.*floor below \([-0-9.]*\).*/\1/p')
  nm=$(echo "$out" | sed -n 's/.*poly at ([-0-9.]*, [-0-9.]*, \([-0-9.]*\)).*/\1/p')
  echo "req=($x,$y,$z) at=($pos) terrainArea=$ta botArea=$ba $vm floorBelow=$fb navZ=$nm"
done
