#!/bin/bash
# The movement half of trace.py: brief.sh DB KEY FROM TO SPEC [M|H|.]
python3 "$(dirname "$0")/trace.py" "$1" "$2" "$3" "$4" "$5" | grep -v 'cast_verified\|cast_unverified\|rotation.cast \|_order \|"kind":"\(burst\|defensive\|blow\|dispel\|target\|guard\|external\)\|defensive_\|carried_ahead\|"state":"accepted\|heal.nothing\|blow_heal\|encounter.walk\|leg_\|move_ability.*landing' | grep " ${6:-.} \|^ .*| MH" | cut -c1-${7:-300}
