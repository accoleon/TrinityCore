# Item 207 — final no-harm LFG regression (slice `healend207`)

The last gate for roadmap item 207, which is **already integrated** on `bots` @ `789b29bf07`
(C++ scored urgency picker + `Bot.Heal.OpenWorld`; SQL migration
`2026_10_05_03_characters_bot_rotation_native_heal_aoe.sql`). Because the picker changes the
target choice of **every** healer rung, the regression is the repo's standard LFG run (~450-500 s):
heals still land, no boot/log flood, no crash-loop.

Slice: `healend207`, branch `slice/healend207` @ `789b29bf07`, 5 bots + headless client,
`--no-wait --launch`, build seeded from `/home/accoleon/wowmidnight/build/warm-207`.

Deployed binary banner (the running worldserver):

```
TrinityCore rev. 789b29bf07c6+ 2026-10-05 18:12:31 -0700 (slice/healend207 branch) (Linux, x86_64, Release, Static)
```

## 1. The shipped rows are applied and carry the band

`characters.updates`:

```
name	state
2026_10_05_03_characters_bot_rotation_native_heal_aoe.sql	RELEASED
```

The seven `native` ladders carry the item-207 `target_hp_pct <=` band
(`SELECT spec_id, LENGTH(ladder), ladder LIKE '%target_hp_pct <=%'`):

```
spec_id	len	has_band
65	3413	1
105	5027	1
256	3319	1
257	2945	1
264	3440	1
270	3978	1
1468	2425	1
```

## 2. The run — a real LFG finder run, 5 bots, 468 s

`Bot.Dungeon.QueueWithoutPlayer = 1` + `Bot.Dungeon.DungeonId = 1` (Wailing Caverns, LFG dungeon 1,
map 43) in the **slice** conf only. The manager seated a proper 1 tank / 1 healer / 3 dps party and
drove the real finder (individual joins → proposal 2 → all accept → teleport in). Roles at seating:

```
| Trailbot       | Player-1-00000006 | dungeon | Tank, Leader   | 1 | - | Tank    | 1 (self-queue) |
| Nolen          | Player-1-0000000C | dungeon | Healer, Leader | 1 | - | Healer  | 1 (self-queue) |
| Conjurus       | Player-1-00000017 | dungeon | Dps, Leader    | 1 | - | Dps     | 1 (self-queue) |
| Sparky         | Player-1-00000022 | dungeon | Dps, Leader    | 1 | - | Dps     | 1 (self-queue) |
| Quiver         | Player-1-00000023 | dungeon | Dps, Leader    | 1 | - | Dps     | 1 (self-queue) |
```

Trailbot took `protection` for its Tank role; **Nolen** (roster monk, guid 12, level 21) took
`mistweaver` for its Healer role (`Bot 'Nolen' role Healer (spec mistweaver, shield tank no) set`).
All five teleported in (`Player <name> is being teleported in to map 43 … Result: 0`).

Run summary (`logs/worldserver/Bots.log` and the console):

```
instance run: 3 pull(s), 2 death(s) - group Party-0-000000000002 on LFG dungeon 1 map 43, 468 s, 29 creature(s) killed (no member of the party is in its dungeon state any more (a member that never enters the world again cannot give its own place up)); the party is out of the run
```

The run was closed at **468 s** (inside the 450-500 s unit) by logging the party out; the run's own
end state was 3 pulls / 29 kills / **2 in-instance deaths** (no wipe — the party kept going; both
deaths were the tank, `Bot 'Trailbot' DIED: killer 'Deviate Guardian' (entry 3637, level 31)` and
`Bot 'Trailbot' DIED: killer 'Deviate Python' (entry 8886, level 30)`).

## 3. Heals land — the party is actually healed

`logs/worldserver/Bots.log` (the `bots` logger writes its own file, not `Server.log`):

```
$ grep -c "heals '" logs/worldserver/Bots.log
32
```

Verbatin sample (mistweaver rungs — `115151 Renewing Mist`, `116849 Life Cocoon`, `116670 Vivify`):

```
Bot 'Nolen' heals 'Trailbot' with ladder spell 115151 (band 95%; 'Trailbot' at 65%)
Bot 'Nolen' heals 'Trailbot' with ladder spell 116670 (band 80%; 'Trailbot' at 61%)
Bot 'Nolen' heals 'Trailbot' with ladder spell 116670 (band 80%; 'Trailbot' at 62%)
Bot 'Nolen' heals 'Trailbot' with ladder spell 116670 (band 80%; 'Trailbot' at 66%)
Bot 'Nolen' heals 'Conjurus' with ladder spell 115151 (band 95%; 'Conjurus' at 61%)
Bot 'Nolen' heals 'Conjurus' with ladder spell 115151 (band 95%; 'Conjurus' at 64%)
Bot 'Nolen' heals nothing: nobody in the party is below its band (ladder spell 116670, band 80%)
```

**The new AoE rung fired.** `116670` (mistweaver Vivify, the item-207 `party_member` AoE rung) is
present in the ladder and cast — 22 mentions in the log, of which 10 are `heals '…'` success lines
and the rest the `heals nothing` band refusals:

```
$ grep -a "Nolen' heals" Bots.log | grep -c 116670
10
$ grep -a -c 116670 Bots.log
22
```

The other six rungs (`85222`, `48438`, `1064`, `596`, `204883`, `355913`, `194509`) are for specs not
in this party — only the mistweaver was seated — so they correctly never appear.

The item-323 verification/refusal form is non-zero as expected (rotation noise from a live party,
not a crash): `58` `REFUSED by the core` and `41` `rotation cast verification FAILED` in `Bots.log`.

## 4. No harm — restart counts and flood markers

```
$ for c in db worldserver bnetserver client; do docker inspect -f '{{.RestartCount}}' wow-healend207-$c; done
wow-healend207-db 0
wow-healend207-worldserver 0
wow-healend207-bnetserver 0
wow-healend207-client 0
```

Boot flood markers, read over the whole `Server.log` **at the post-migration boot** (before a later
`reload config` truncated the file — that reload is why a re-count reads 0):

```
Missing name                       0
did not match dbc effect data      159
```

`Missing name` is **0** — the migration adds no config key, so nothing reads an undefined key. The
159 `did not match dbc effect data` lines are the routine spell-script vs client-DBC mismatch set the
script loader emits on every boot (`spell_warl_doom`, `spell_pri_vampiric_embrace`, …); they are
unchanged in kind by this migration and are not a flood of a new line.

## 5. Verdict

**Nothing regressed.** On the integrated `bots` @ `789b29bf07`, an LFG run over 468 s healed normally
(32 `heals '…'` lines), the new AoE rung `116670` fired (22 mentions / 10 heals) with the `band 80%`
aim, the party fought to 29 kills with 2 tank deaths and no wipe, every container's `RestartCount`
stayed 0, and no `Missing name` line was emitted at boot.

## 6. Method notes / limitations (recorded, not hidden)

* **Human-queue path not used — the brief's documented fallback was.** The headless client's
  character `Amelia` is level 17, while the roster's low-level healers are Nolen (monk, 21) /
  Hadrian (paladin, 34) / Morlune (priest, 39); the human-fill requires a non-healer role tick AND
  `Bot.Dungeon.MaxLevelDelta` raised, and even then the fit's most-constrained-first rule lets a
  hybrid take the tank slot, starving the healer slot (a live dead-end measured this pass). The
  brief authorises the fallback (`Bot.Dungeon.QueueWithoutPlayer = 1` + `DungeonId`); it is still a
  genuine finder run — individual `JoinLfg`, `SMSG_LFG_PROPOSAL_UPDATE`, `Proposal 2 is complete
  (dungeon 1): 5 member(s) accepted, the group is made.`, `is being teleported in … Result: 0`.
* **First attempt seated a healer-free party.** With `Bot.AutoLogin.Max = 5` the online pool was the
  high-level bots (30-42), outside Wailing Caverns' level band (ContentTuning 193 = 8-30); and the
  manager's LFG role assignment is sticky per member, so the monk's early tank slot could not be
  reassigned. Reset = park all, clear `lfg_data`/`group_member`/`groups`, relocate the bots to map 0,
  and re-log in warriors first (tank settles on a warrior) then the monk (healer).
* A bot that logs in standing on a far map in water/falling is refused the dungeon teleport
  (`Result: 4`, `TeleportTo` silent refusal); Nolen had to be staged alive on map 0 with
  `bots goal Nolen none` before it would enter.
* Nothing in the slice **tree** changed: it is exactly `bots` @ `789b29bf07`. Only the slice conf
  (`stacks/active/healend207/configs/bots.d/bots.conf`: `QueueWithoutPlayer`, `DungeonId`) and the
  slice DB were touched; all are outside the commit and die with `op=rm`.
* **Pre-change boot baseline not booted.** The change is DB-only and the migration is already in
  `bots`' tree and applied at the clone's boot; there is no un-apply on this slice. The flood counts
  above are absolute; `Missing name = 0` is the decisive "no flood" reading and is unaffected by the
  migration.
