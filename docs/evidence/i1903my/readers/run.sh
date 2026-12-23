#!/bin/bash
export PYTHONDONTWRITEBYTECODE=1
exec nice -n 19 uv run --no-project -q --with click --with rich python -B "$@"
