# item 369 smart_scripts acceptance (slice sai369)
K (killcredit_kept_nag in header) = 291 (round 0 file); 290 after round-1 drop-keys.
Baseline without file: 0 SmartAIMgr lines in Server.log; DBErrors.log carries 72 SmartAIMgr lines for entries not in the file (pre-existing).
Round 0 (3805 rows): (a) killcredit nags in file = 291, (b) other = 2 (Link Source Event not found 188972; Link Event 1 not found 185882).
Round 1 (3800 rows, 3 drop-keys): (a)=290, (b)=0. Boot 2 and a third plain restart: (a)=290, (b)=0, updater applied the file once, nothing new after.
Total SmartAIMgr ERROR lines in DBErrors.log: 362 (290 file + 72 unrelated).
Caveat: re-boot DB was reset by running the file's own DELETEs + removing its updates row, not a fresh DB (AIName UPDATEs persisted).
