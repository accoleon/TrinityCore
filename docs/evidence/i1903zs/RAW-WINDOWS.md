# Raw windows

Ten keys +21, seconds 0 to 480, build 6f944300bf8, in `/home/accoleon/wowmidnight-runtime/evidence/i1903zs`:

    f8cc20eb1908adeee31f5f51694b5351  bots-events.sqlite.zst
    550162f07462b6ccc32c7af380693e18  Bots.log.zst
    7ad7b3b426f6bab97cc9953e88a65af9  Server.log.zst
    404d1104098df7981e4010f57c8c23ab  DBErrors.log.zst

The set before the change is `i1903yx-work/yx.sqlite` (run 3, 14 keys). The `.sql` files are the queries behind the tables:
`sqlite3 -readonly <database> < file.sql`.
