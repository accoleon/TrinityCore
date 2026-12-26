#!/bin/sh
exec uv run --quiet --with 'click>=8.5,<9' python3 "$@"
