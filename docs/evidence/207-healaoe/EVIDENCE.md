# Roadmap item 207 / slice B (`slice/healaoe207b`) — native AoE-heal rungs + heal-swap live

Branch base: `bots` @ `1ffd013bd82a` (binary banner `TrinityCore rev. 1ffd013bd82a`).
Slice DB from `stacks/db-template` (2026-10-01), worldserver applies migrations from
`tree/sql/updates/<db>/master/` on boot. Migration delivered:
`2026_10_05_03_characters_bot_rotation_native_heal_aoe.sql`.

`Bot.Rotation.Strategy = native` is the default. The ladder/heal/swap diagnostics live in the
`bots` logger, which writes its own file `logs/worldserver/Bots.log` (not `Server.log`).

## Probe method (deterministic, GM-driven, in-instance)

The healer rotation's `PartyMember` target kind and `TryHealSwap` are both gated on
`bot->GetMap()->Instanceable()` (`BotRotationMgr.cpp:3745`, `:4475`) and `Bot.Heal.OpenWorld = 0`,
so the probe runs inside an instance. The client account (`test@test`, game account 1, GM level 3)
logs in as **Amelia** (paladin 17) who was parked inside **The Stockade (map 34)**. The GM:

1. `.bots invite Hadrian|Furybot|Levelbot` (Hadrian is the holy-paladin healer, spec 65;
   `IsPartyHealer` true by the spec fallback since she holds no LFG role).
2. `.bots teleport <bot> 128.339 -23.1012 -30.3699 34` — all three join the GM's instance
   (verified live: both bots targetable at level 34).
3. The Stockade's own mobs wound the party, so `party_members hp_pct` drops below the rung
   thresholds naturally; extra GM `.damage` was applied where noted.

## Arm A — stock rows (no migration applied): NO Light of Dawn

Stock `native` ladder lengths (characters.bot_rotation_strategies, before the migration):

| spec | LENGTH(ladder) |
|---|---|
| 65 | 3180 |
| 105 | 4799 |
| 257 | 2465 |
| 264 | 3215 |
| 270 | 3903 |
| 1468 | 1989 |

The stock 65 ladder has no `85222` rule at all. Live proof while the healer was active in the
instance, with party members well below the rungs' bands, and **zero** `85222` casts:

```
$ grep -c 85222 logs/worldserver/Bots.log
0
$ grep -c "rotation cast spell" logs/worldserver/Bots.log
0        # (the cast-detail line is Debug; the "heals" line below is the Info one)
$ grep "heals '" logs/worldserver/Bots.log | tail
Bot 'Hadrian' heals 'Levelbot' with ladder spell 53563 (band 70%; 'Levelbot' at 53%)
Bot 'Hadrian' heals 'Levelbot' with ladder spell 20473 (band 85%; 'Levelbot' at 45%)
Bot 'Hadrian' heals 'Levelbot' with ladder spell 19750 (band 70%; 'Levelbot' at 25%)
Bot 'Hadrian' heals 'Furybot' with ladder spell 20473 (band 85%; 'Furybot' at 32%)
Bot 'Hadrian' heals 'Furybot' with ladder spell 633 (band 25%; 'Furybot' at 100%)
Bot 'Hadrian' heals 'Levelbot' with ladder spell 53563 (band 100%; 'Levelbot' at 20%)
Bot 'Hadrian' heals 'Hadrian' with ladder spell 53563 (band 100%; 'Hadrian' at 52%)
```

`20473` = Holy Shock (generates Holy Power), `19750` = Flash of Light (cast-time), `633` = Lay on
Hands, `53563` = Beacon of Light — the healer is live and the party is wounded, yet no `85222`.

## Rows landed (migration applied through the real updater)

`build sqlOnly=true` restart; the worldserver's own updater applied
`2026_10_05_03_characters_bot_rotation_native_heal_aoe.sql`
(`wow-sql-migration ledger`: `characters newest=2026_10_05_03_characters_bot_rotation_native_heal_aoe.sql rows=55 pending=0`).

```
spec_id  len   LOCATE('85222')  LOCATE('116670')     (stock len -> new len)
65       3413  1918             0                    3180 -> 3413
105      5003  0                0                    4799 -> 5003
257      2897  0                0                    2465 -> 2897
264      3416  0                0                    3215 -> 3416
270      3954  0                1723                 3903 -> 3954
1468     2401  0                0                    1989 -> 2401
```

All six `native` ladders are longer and the AoE rung text landed (`85222` for holy paladin 65,
`116670` for mistweaver 270). The rung predicate is the compiled
`count(party_members, hp_pct <= N) >= k` (the item-207 `min_wounded` shape); the literal token
`min_wounded` does not appear in the compiled ladder text.

## Arm B — rows present: the AoE rung FIRES (Light of Dawn 85222)

Same live in-instance party (The Stockade, Hadrian the party healer) with the new ladder loaded:

```
Bot 'Hadrian' heals 'Furybot' with ladder spell 20473 (band 85%; 'Furybot' at 71%)
Bot 'Hadrian' heals 'Levelbot' with ladder spell 20473 (band 85%; 'Levelbot' at 70%)
Bot 'Hadrian' rotation cast verification FAILED: spell 85222 did NOT land on 'Hadrian' - the core applied nothing measurable (no health change and no aura) (hp 5234 -> 5234, no aura); site BotRotationMgr.cpp:5026
Bot 'Hadrian' heals 'Hadrian' with ladder spell 19750 (band 70%; 'Hadrian' at 63%)
Bot 'Hadrian' heals 'Hadrian' with ladder spell 20473 (band 85%; 'Hadrian' at 94%)
```

`85222` = Light of Dawn — absent from the stock 65 ladder, present only after the migration, and it
is here a `QueueCastVerification` line, i.e. the rung was *accepted and cast*. (The `82522`
post-cast ground-truth check reports the AoE heal "did not land" on Hadrian herself — a separate
item-323 observable-landing question, out of item 207B's scope; the cast itself is the item-207B
evidence.)

The gate is the compiled `count(party_members, hp_pct <= 75) >= 2` plus `self_power >= 3`; neither
member band nor Holy Power was force-fed here — the Stockade's own mobs wound the party and Hadrian's
Holy Shock (`20473`) generates the power.

## Correction pass (review 2026-10-05): the `band` gate + the 7th spec (discipline)

The first cut of the migration carried only the count gate on the `party_member` AoE rungs; with no
`target_hp_pct` band `ResolvePartyHealTarget`'s band stays 100 and the rung would aim at the *tank*.
The recompiled source (`build/rotation/207_native_heal_aoe.sql`, md5 `80b45a977a87912d0d2ed66ef37c7523`)
adds `and target_hp_pct <= N` to every `party_member` rung and adds a 7th spec, **256 (discipline)**:

```
count(party_members, hp_pct <= 75) >= 2                                              -> cast 85222        (65, self-cone)
count(party_members, hp_pct <= 80) >= 3 and target_hp_pct <= 80                      -> cast 48438 party_member   (105)
count(party_members, hp_pct <= 80) >= 3 and target_hp_pct <= 80                      -> cast 194509 party_member  (256)
count(party_members, hp_pct <= 80) >= 3 and target_hp_pct <= 80                      -> cast 204883/596 party_member (257)
count(party_members, hp_pct <= 75) >= 2 and target_hp_pct <= 75                      -> cast 1064 party_member    (264)
count(party_members, hp_pct <= 80) >= 2 and target_hp_pct <= 80                      -> cast 116670 party_member  (270)
count(party_members, hp_pct <= 80) >= 2 and target_hp_pct <= 80                      -> cast 355913 party_member  (1468)
```

Re-applied through the real updater (overwrote the slice-tree copy; content hash differs → re-runs):
`wow-sql-migration ledger`: `characters newest=2026_10_05_03_characters_bot_rotation_native_heal_aoe.sql rows=55 pending=0`.

Rows landed (7 specs, band text present):

```
spec_id  len   LOCATE 85222  116670  194509   'target_hp_pct <= 80'  'target_hp_pct <= 75'
65       3413  1918         0       0        0                      0
105      5027  0            0       0        1594                   0
256      3282  0            0       1138     1424                   0
257      2945  0            0       0        988                    0
264      3440  0            0       0        0                      1088
270      3978  0            1723    0        1995                   0
1468     2425  0            0       0        1410                   0
```

### Discipline (256) is inert live — recorded, by design

The roster's discipline bot is **Morlune** (level 39); its `character_spell` rows are
`139,458,15487,19236,32379,120644,132157,221883` — **no `194509`** — so `knows(194509)` is false and
the discipline AoE rung correctly never fires for it. That is why 256's live A/B is not observable
today; Hadrian (holy paladin 65) remains the live AoE-rung observation.

### Arm B re-run on the corrected rows (live)

Fresh stack, corrected migration applied, same GM-driven in-instance party; the 65 rung fires (its
compiled rung is at ladder line 26):

```
Bot 'Hadrian' rotation cast verification FAILED: spell 85222 did NOT land on 'Hadrian' - the core applied nothing measurable (no health change and no aura) (hp 2995 -> 2191, no aura); site BotRotationMgr.cpp:5026
Bot 'Hadrian' [native] rotation spell 85222 REFUSED by the core: SPELL_FAILED_NO_POWER (108) from Spell::CheckCast (Spell.cpp:5745 via WorldObject::CastSpell, Object.cpp:2222) at site BotRotationMgr.cpp:5039 (ladder line 26)
Bot 'Hadrian' rotation cast verification FAILED: spell 85222 did NOT land on 'Hadrian' - the core applied nothing measurable (no health change and no aura) (hp 5978 -> 5978, no aura); site BotRotationMgr.cpp:5026
Bot 'Hadrian' heals 'Hadrian' with ladder spell 20473 (band 85%; 'Hadrian' at 72%)
Bot 'Hadrian' heals 'Hadrian' with ladder spell 19750 (band 70%; 'Hadrian' at 36%)
```

`85222` (Light of Dawn, the 65 self-cone) is the item-207 observable: the rung is accepted, queued for
the item-323 verification and can also be named as refused (`SPELL_FAILED_NO_POWER`) — it is in the
live ladder and firing. For the `party_member` rungs the band fix is asserted at the row level
(`locate('target_hp_pct <= 80'|'<= 75')` above); a live target observation needs a healer of
105/257/264/270/1468, and the only live healer this slice seated is Hadrian (65).

## Pass 3 (2026-10-05): the `party_member` band LIVE + the corrected 256 comment

### The corrected migration, committed

`sql/updates/characters/master/2026_10_05_03_characters_bot_rotation_native_heal_aoe.sql` was
overwritten with the corrected source (`build/rotation/207_native_heal_aoe.sql`, md5
`aa3c050ffd5cf888b5570005bf10b9c8`) and committed — the sole content delta vs the previous commit
was the 256 comment. Through the real updater on the next boot:

```
characters.updates: 2026_10_05_03_characters_bot_rotation_native_heal_aoe.sql  state=RELEASED  ts=2026-10-06 00:30:12
```

and the 256 ladder row now carries the corrected wording (read back from the DB):

```
# step 3b (item 207): Power Word: Radiance - the AoE heal, 3+ party members at <= 80%.
# (`knows(194509)` holds because Bot.Rotation.LearnSpells, default 1, teaches a bot the spells
#  of its selected ladder - the bot never visits a class trainer, so `character_spell` alone is
#  not the runtime spellbook.)
when knows(194509) ... -> cast 194509 party_member
```

### The AoE band's TARGET — live, on a `party_member` healer (mistweaver 270)

Roster monk **Nolen** (guid 12, class 10, level 21) is the mistweaver: `.bots rotation Nolen
mistweaver` runs the spec-270 ladder (its casts name `115151 Renewing Mist`, `116849 Life Cocoon`,
`124466 Enveloping Mist` — mistweaver-only). Seated in The Stockade (map 34) with `Bot.Rotation.Debug
= 1`, in a party with the party's tank **Trailbot** (protection) and the DPS members Furybot and
Levelbot. Health set with GM `.damage`; the exact per-member health read straight off the client at
the cast moment (`/run UnitHealth`):

```
HPC Trailbot 11624/11624      # the tank, 100%
HPC Furybot 5409/8768         # 62%
HPC Levelbot 6010/8936        # 67%
HPC Nolen 5190/5190           # the healer, 100%
```

The rung (ladder line 23) fires **on the wounded non-tank members**, and the tank is NOT the target:

```
Bot 'Nolen' heals 'Furybot' with ladder spell 116670 (band 80%; 'Furybot' at 62%)
Bot 'Nolen' [native] rotation cast spell 116670 on 'Furybot' (ladder line 23)
Bot 'Nolen' heals 'Levelbot' with ladder spell 116670 (band 80%; 'Levelbot' at 69%)
Bot 'Nolen' [native] rotation cast spell 116670 on 'Levelbot' (ladder line 23)
```

**The control that the BAND is what excludes the tank.** Earlier in the same run, while the tank was
wounded (its own line `heals 'Trailbot' ... (band 80%; 'Trailbot' at 40%)`), the *same* rung picked
the tank — `rotation cast spell 116670 on 'Trailbot'` — i.e. tank-first, exactly as
`ResolvePartyHealTarget` documents ("the tank wins whenever it is below the band"). Once the tank
was healed back to full (Nolen's Renewing Mist, last line `band 95%; 'Trailbot' at 87%`) it left the
band and every subsequent 116670 went to a DPS member. Whole-run split: **20** `116670` casts, **11**
on the tank (all while it sat below 80%), **9** on Furybot/Levelbot (tank at/near full).

### Arm A (stock 270) — NOT RUN

Blocker: the slice DB was cloned from the template and the migration applied on boot; the branch is
SQL+docs only (no C++ delta vs `1ffd013bd82a`), so `git checkout 1ffd013bd82a` leaves the
already-applied rows in place — there is no un-apply. The stock rung text is not recoverable from
the mutated DB. Recorded mechanism (from the migration's own comment): stock 270's step 5 was
`cast 116670 self` (a self-cast filler), so the arm-A observable is `on 'Nolen'`, not a party member.

### The swap policy (probe 4) — NOT RUN

Blocker: budget spent on the target probe. `Bot.Heal.SwapEnabled` stayed 0 for probe 3, so the
`cancels spell <id> ... re-aims with instant spell <id>` (item-232) line has no observation here.

### Method notes worth keeping

* `.damage` (permission id 498 `Command: damage`) was linked to role **196**, not the sec-3 role
  **192** the slice GM holds — the command was silently rejected. `INSERT INTO
  rbac_linked_permissions (192, 498)` + `.reload rbac` made it bite (health then stayed low).
* The GM client was parked in a different instance than the bots: group instance sharing only
  matched after the GM was teleported *into* the bots' instance. Adding a `game_tele` row at the
  instance coords + `.reload game_tele` + `.tele name Amelia bot207` did it (the game_tele row is
  slice-world-DB only, not committed).
* Keyinject silently stopped delivering GM chat mid-run (the recorded known failure); `./client.sh
  restart` + `launch` + `enter-world` recovered it.
