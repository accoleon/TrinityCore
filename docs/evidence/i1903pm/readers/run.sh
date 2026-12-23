#!/bin/sh
# run.sh READER.py [args]: a reader of this directory with mplus-compare's dependency.
exec uv run --quiet --no-project --with 'click>=8.5,<9' --python 3.12 python "$(dirname "$0")/$@"
