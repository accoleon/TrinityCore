#!/usr/bin/env bash
# Five premade raids in one stage file: run V's execution-ranked rosters (role-substituted to pass the 2/5/18
# raid finder role check), their `defaults goal raiding` lifted into one block, the rosters composed.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
src=/home/accoleon/wowmidnight-runtime/stacks/active/i1763v2/tree/docs/evidence/i1763v/exec/stages
tmp=$(mktemp -d)
for k in vNkXcCVTYx2p8BZD-3 4FPYv9xTKHgcLfrM-2 YrXcwT3CxzbGtPQg-1 4XywCMHbAdz9fcKr-15 c8N64RMyFKbCwGJD-2; do
  awk '/^defaults$/{skip=1; next} skip && /^[ \t]/{next} {skip=0; print}' "$src/one-$k.stage" > "$tmp/$k.stage"
  files+=("$tmp/$k.stage")
done
/home/accoleon/wowmidnight/tools/stage-library/stage-library compose "${files[@]}" --out "$tmp/raids.stage"
{ printf '# item 1748: five premade raids staged at once (run V execution set)\n%s\n  goal raiding\n%s\n\n' defaults "${1:-}"; cat "$tmp/raids.stage"; } > "$here/stages/five-raids${2:-}.stage"
rm -rf "$tmp"
