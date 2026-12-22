#!/bin/bash
# wave-b.sh L20 L24: four +20 (suffixes L20a..d) and four +24 parties (L24a..d) on the ordinary map, the build's own gathers. Run from the repository root.
set -euo pipefail
E=$PWD/stacks/active/i1903ip/tree/docs/evidence/i1903ip
for s in a b c d; do
    ./stack.sh stage i1903ip "$E/den-key20.stage" --suffix "$1$s" | tail -1
    ./stack.sh stage i1903ip "$E/den-key24.stage" --suffix "$2$s" | tail -1
done
