# Keystone run rows in the structured event log

`ChallengeModeRun` writes these from its own state (`Bots/BotKeystoneEvents.cpp`), once per party with a bot in the instance.
The row is about the party's leader when it is a bot there, else another of its bots; `group` and `instance_id` are the join key.

| row | written | payload |
|---|---|---|
| `Group.run.keystone` `result=running` (existing) | the timer runs; key start = `t - elapsed_ms` | `challenge_mode`, `level`, `affixes`, `elapsed_ms`, `limit_s`, `difficulty`, `holder`, `seconds` |
| `Group.run.keystone_forces` | the scenario's Enemy Forces total changes while the timer runs | `challenge_mode`, `level`, `map`, `forces` (total after), `added`, `forces_need`, `criteria`, `entry` (creature of a KillCreature criteria, else 0), `elapsed_ms` |
| `Group.run.keystone_penalty` | a death while the timer runs | `challenge_mode`, `level`, `map`, `died`, `died_guid`, `added_s`, `penalty_s` (total), `deaths`, `affix` (the affix that sets the seconds; 0 = base), `elapsed_ms` |
| `Group.run.keystone_complete` | the scenario completes | `challenge_mode`, `level`, `map`, `elapsed_ms` (with penalties), `limit_ms`, `in_time`, `upgrade_levels`, `deaths`, `penalty_s`, `forces`, `forces_need` |

A run that ends without completion writes no `keystone_complete`; `Group.run.end` is its only end row.

## Example rows

Illustrative payloads laid out by the emitter. No row was observed: each needs a bot inside a running keystone, and no
console or GM command writes one without that (`.mythicplus forces` and `timer` act on a player in a running keystone).

    keystone_forces   {"group":"<guid>","instance_id":1,"challenge_mode":<id>,"level":2,"map":2825,"forces":<total>,"added":35,"forces_need":<need>,"criteria":117123,"entry":<Nanea>,"elapsed_ms":900000}
    keystone_penalty  {"group":"<guid>","instance_id":1,"challenge_mode":<id>,"level":2,"map":2825,"died":"<name>","died_guid":<n>,"added_s":5.0,"penalty_s":10.0,"deaths":2,"affix":0,"elapsed_ms":640000}
    keystone_complete {"group":"<guid>","instance_id":1,"challenge_mode":<id>,"level":2,"map":2825,"elapsed_ms":1800000,"limit_ms":1921000,"in_time":true,"upgrade_levels":1,"deaths":2,"penalty_s":10.0,"forces":<total>,"forces_need":<need>}

## Party run check

    DB=stacks/active/<slice>/logs/worldserver/bots-events.sqlite
    sqlite3 -readonly $DB "select run_id,t,type,payload from event where subsystem='Group' and feature='run' and type in ('keystone_complete','keystone_forces','keystone_penalty') order by t"
    # forces: each total is the previous one plus `added` (one row per party and change)
    sqlite3 -readonly $DB "select count(*) from (select json_extract(payload,'$.forces')-json_extract(payload,'$.added') as prev, lag(json_extract(payload,'$.forces')) over (partition by run_id,json_extract(payload,'$.group'),json_extract(payload,'$.instance_id') order by t,id) as last from event where subsystem='Group' and feature='run' and type='keystone_forces') where last is not null and prev<>last"   # 0
    # one completion row per completed party, matching the server line "Mythic+: keystone ... completed in instance"
    sqlite3 -readonly $DB "select json_extract(payload,'$.group'),count(*) from event where subsystem='Group' and feature='run' and type='keystone_complete' group by 1,run_id"
    # one penalty row per death line "died in keystone" of Server.log
    sqlite3 -readonly $DB "select count(*) from event where subsystem='Group' and feature='run' and type='keystone_penalty'"

## Offline checks

`tests/run-offline-tests.sh`: 719239 assertions in 392 test cases pass (`[keystone]`: 5 assertions).
`tools/tests/bot-event-log-schema.py`: ok, schema unchanged (v8). `wow-sql-migration check`: ok, no SQL added.
