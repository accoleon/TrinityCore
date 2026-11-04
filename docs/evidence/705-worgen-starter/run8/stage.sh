#!/bin/bash
# stage.sh <slice> <botname> : fresh Worgen mage (22/8) at 14222 accepted, standing at Crowley 35566, guide step_order 44
S=$1; N=$2; O=/home/accoleon/wowmidnight/tools/observe/observe
$O $S console ".bots create $N 22 8"
$O $S wait --log Bots.log --grep "Bot '$N'.*selects guide" --from boot --timeout 90 | tail -1
$O $S console ".bots mode $N staged"
for q in 14078 14091 14094 14098 14093 14099 14265 14269 14273 14275 14277 14278 14280 14291 14289 14288 14290 14287 14285 14286 14157 28850 14154 24930 26129 14159 14204 14214 14293 14294 14212 14218 14221; do
  $O $S console ".bots quest $N reward $q" | tail -1
done
$O $S console ".bots quest $N add 14222"
$O $S console ".bots teleport $N -1619.6 1498.1 32.9 654"
$O $S console ".bots guide stage $N 44"
