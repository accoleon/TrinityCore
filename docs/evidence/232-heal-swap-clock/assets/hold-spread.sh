#!/usr/bin/env bash
# Item 232 (clock half) A/B fixture: hold the health spread the heal swap needs.
#
# Why a script and not only the addon: the swap needs the healer's cast-time heal to be *aimed at a
# member that another member has fallen at least `Bot.Heal.SwapDeltaPct` below*, and the ladder's
# `party_member` selection prefers the party's tank while it is inside the rule's band. So the tank
# (Trailbot, protection warrior = the tank role) has to sit inside the 19750 rule's 70% band while a
# second member (Everard) sits lower. Left alone the ladder tops the tank *above* 70 with its instant
# rungs and the cast-time heal then goes to the lowest member - no member left below the cast's
# target, which is the "no member is N point(s) or more below" decline, not the swap.
#
# The addon (SwapDamage, installed in the slice's own client) supplies the continuous damage stream on
# the *selected* member (the tank here): an addon cannot select a unit in this client (`TargetByName`
# is gone, `TargetUnit` is Blizzard-only), so the selection is made once from outside and the stream
# rides it. This script re-seeds the two healths the stream's rate cannot hold by itself.
#
# Every cycle, on the slice's own client: tank -> 50%, second member -> 35%.
#
#   ./hold-spread.sh <slice> <cycles>
set -u

SLICE="${1:-healswap232}"
CYCLES="${2:-40}"
CLIENT_SH="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)/client.sh"

type_line() { "$CLIENT_SH" "$SLICE" type "$1" >/dev/null 2>&1 || true; }

for i in $(seq 1 "$CYCLES"); do
    printf 'cycle %s/%s\n' "$i" "$CYCLES"
    type_line "/target Trailbot"
    type_line ".modify hp 1000000"      # sets current = max: a full reset
    type_line ".damage 500000"          # ... then 50%
    type_line "/target Everard"
    type_line ".modify hp 1000000"
    type_line ".damage 650000"          # ... then 35%
    sleep 6
done
