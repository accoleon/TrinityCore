#!/bin/bash
# sweep.sh IN.txt WORKDIR: the replay with the step within which two windows count as equally dangerous set to a tenth, eighth, ... half of the fullest health (replay.sh first: WORKDIR is its OUTDIR).
# "saved" sums, over the bellows with a raid cooldown, how much rarer a death within 9 s was with one than without (per-bellow.txt; the same pulls, an association).
E=$(cd "$(dirname "$0")" && pwd)
row() { awk -v n="$1" '/^bellows/{next} / \| /{t++; split($0,a," \\|"); m=split(a[2],b," "); for(i=1;i<=m;i++){split(b[i],c,":"); r[c[1]]++; if(c[2]!="-")k[c[1]]++}} END{split("0 .24 .40 .07 .17 .48 .08",s," "); for(i=2;i<=7;i++){v+=k[i]*s[i]; o=o sprintf(" %d:%d/%d",i,k[i],r[i])} printf "%-10s%s  saved %.1f\n",n,o,v}'; }
"$2/replay_old" "$1" | row before
for d in 10 8 6 5 4 3 2; do D=$2/step$d; mkdir -p "$D"; cp "$2"/new/* "$D/"; sed -i -E "s/worst\) \* [0-9.]+f \/ fullest/worst) * $d.0f \/ fullest/" "$D/BotCooldownPlanner.cpp"
    nice -n 19 g++ -std=c++23 -O2 -w -I"$D" -I"$2/inc" "$E/replay.cpp" "$D"/*.cpp -o "$D/run" && "$D/run" "$1" | row "1/$d"; done
