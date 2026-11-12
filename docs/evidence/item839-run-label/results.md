# item 839 run label (slice-839; Level=1 starts 1-3, Level=0 start 4)
Replies: start1 (run 2, pre-fix reply format, label set) ; build b158bd132238: run 3 "label (none)" then "label counterfactual"; run 4 "label fixed"; run 5: "bad label!" -> usage line, label stays (none); Level=0: "event log off", run rows 5 -> 5.
## sqlite3 run table
5|b158bd132238+|
4|b158bd132238+|fixed
3|b158bd132238+|counterfactual
2|96d50622ce09+|counterfactual
## telemetry runs --by-label
label           runs  first run  last run  builds  events
                   2          1         5       2     787
counterfactual     2          2         3       2    1567
fixed              1          4         4       1     774
(the rows: telemetry slice-839 runs; file /home/accoleon/wowmidnight-runtime/stacks/active/slice-839/logs/worldserver/bots-events.sqlite)
