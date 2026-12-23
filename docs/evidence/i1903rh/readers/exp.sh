#!/bin/bash
# exp.sh NAME 'python replace script on s (planner), h (header), v (volley)' : one variant of the new planners
# run beside volley.sh, after it (its output in sim/); T: the tree
T=${T:?}; cd "$(dirname "$0")/sim"; N=$1; rm -rf x_$N; cp -r new x_$N; for f in BotSoakPlanner BotDispelPlanner; do for x in h cpp; do cp $T/src/server/game/Bots/$f.$x x_$N/; done; done; cp ../volley.cpp x_$N/main.cc
python3 - "x_$N" "$2" <<'P'
import sys
D=sys.argv[1]; F={'s':'BotSoakPlanner.cpp','h':'BotSoakPlanner.h','d':'BotDispelPlanner.cpp','dh':'BotDispelPlanner.h','v':'main.cc'}
T={k:open(D+'/'+f).read() for k,f in F.items()}
def R(k,a,b):
    assert a in T[k],(k,a); T[k]=T[k].replace(a,b)
exec(sys.argv[2])
for k,f in F.items(): open(D+'/'+f,'w').write(T[k])
P
nice -n 19 g++ -std=c++23 -O2 -w -Ix_$N -Iinc -include functional -include StringFormat.h -include algorithm -include vector -include string -x c++ x_$N/main.cc x_$N/*.cpp -o x_$N/v && nice -n 19 x_$N/v in.txt ${3:-20} > x_$N/new.txt && cp old.txt x_$N/ 2>/dev/null; python3 ../vsum.py x_$N | tail -4 | grep after | sed "s/^/$N /"
