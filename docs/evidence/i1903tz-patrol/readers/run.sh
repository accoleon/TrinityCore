#!/bin/bash
# run.sh READER ARGS: a reader with this directory on its path, reading archives with python -I
cd "$(dirname "$0")"; f=$1; shift; python3 -I -c "import sys; sys.path.insert(0,'.'); sys.argv=['$f']+sys.argv[1:]; exec(open('$f').read())" "$@"
