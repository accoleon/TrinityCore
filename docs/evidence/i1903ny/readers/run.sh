#!/bin/sh
# run.sh READER [ARGS]: a reader with mplus-compare's dependencies.
d=$(dirname "$(readlink -f "$0")"); s=$1; shift
exec uv run --quiet --with 'click>=8.5,<9' python "$d/$s" "$@"
