# i1882a: bot SQL squash - end-state equality

Three characters databases, every table checksummed with `sums.sh` (`CHECKSUM TABLE` + md5 of `SHOW CREATE TABLE`):

- c: `chfresh_base` - empty DB, base SQL + the updater over the base tree's `sql/` (`fresh.sh`, tree 73e9d6581b)
- a: `chfresh_new` - the same over this branch's `sql/`
- b: the slice's `characters` DB (template + base tree applied), upgraded by a `./dev-loop.sh --stack i1882a --sql` boot of this branch

Files: `sums-fresh-base.txt` (c), `sums-fresh-new.txt` (a), `sums-slice-before.txt` / `sums-slice-after.txt` (b before/after),
`cmp-fresh.txt` (c vs a, every table: name, checksum c, checksum a, ddl c, ddl a).

c vs a: all 223 tables equal except `updates` (the file list) and `bot_nav_link`, whose 116 rows are equal apart from
the AUTO_INCREMENT `id` of the 80 guide-owned swim rows and `created_at` (sorted content without those two columns:
md5 163a2ffb78f1173a in a, b and c). The base history inserted and deleted those rows once per earlier encounter-guide
file, burning ids; every regeneration of the encounter file re-inserts them with new ids on any DB already.

b before vs after: equal on every touched table; the differing tables are runtime ones the slice's bots write.
