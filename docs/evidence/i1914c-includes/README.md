# Include cost of the bot headers

- `ranking-base-dep-files.txt`: the base's headers by the files that read them (the compiler's `.d` files, precompiled headers included)
  times the commits that changed them among the last 200 of `bots`; written by `rank_by_dep_files.py <build> <tree>`.
- `headers-before-after.txt`, `files-per-commit.txt`: before and after, by the `#include` lines (`bot_includes.py <tree> rank|who|cuts`), whose
  counts for the base equal those of the `.d` files. A past change of a moved declaration counts for the header it was in.
- The branch was not compiled when these were written: a build adds or removes single includes.
