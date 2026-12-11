# Does a taunt during Possession Barrage (1284103) break Nek'zali's cast?

Slice i1678 at bots 1c11bec331 plus a temporary trace in `Spell::cancel` / `Spell::finish` for a creature casting
1284103 (state, `isMoving()`, motion master top type, her victim, the cast's unit target, `HasSpellFocus()`,
backtrace), removed before the commit. Raid: the reference kill's 25 players (`nekzali.stage`, suffix z; round 2
`nekzali-round2.stage`, suffix y, logs roster z out), `goal raiding`, raid finder wing 3316 (slice conf:
`Bot.Raid.Enabled = 1`, `Bot.Stage.SkipFinderItemLevel = 1`).

`taunt_watch.py` follows Server.log; on each `casts 1284103 Possession Barrage on <tank A>` it has the other tank
taunt her `<offset>` s later (`.bots cast <tank B> 355|6795 creature:259927 100`; the trailing 100 clears that bot's
cooldowns and global cooldown) and, with `--hold N`, sets her back to 95% health (`.bots enemyhp`) so Stage One and
its 36 s Barrage timer last. Offsets in `taunt-offsets.md` are measured: the taunt's event time in the bot event
database minus the watcher's read of the cast-start line.

| # | pull | t (s) | tank A (cast target) | taunt inside the cast | her victim at cast end | end | echoes |
|---|---|---|---|---|---|---|---|
| 1 | 1 | 28.0 | Vorgufenz | +3.64 s Hornarbrisz Taunt 355 | Hornarbrisz | completed | 4 at Vorgufenz |
| 2 | 1 | 64.0 | Hornarbrisz | Growl refused (91 NOT_READY) | Hornarbrisz | cancelled at 65.2 s: Stage One -> Intermission, the script's `InterruptNonMeleeSpells` | 0 |
| 3 | 1 | 204.0 | Hornarbrisz | Growl refused (91) | Hornarbrisz | completed | 4 at Hornarbrisz |
| 4 | 2 | 28.0 | Hornarbrisy | +3.64 s Vorgufeny Growl 6795 | Vorgufeny | completed | 4 at Hornarbrisy |
| 5 | 2 | 64.0 | Hornarbrisy | +3.64 s Vorgufeny Growl | Vorgufeny | completed | 4 at Hornarbrisy |
| 6 | 2 | 100.0 | Hornarbrisy | +3.64 s Vorgufeny Growl | Vorgufeny | completed | 4 at Hornarbrisy |
| 7 | 2 | 136.0 | Vorgufeny | +1.14 s Hornarbrisy Taunt 355 | Hornarbrisy | completed | 4 at Vorgufeny |
| 8 | 2 | 172.0 | Vorgufeny | (+5.14 s, after the cancel) | Vorgufeny | cancelled at 175.0 s, 3.0 s in: her Essence Rend line 1287427 (a channel) takes the channel slot and `Unit::SetCurrentCastSpell` interrupts the generic cast | 0 |
| 9 | 2 | 208.0 | Vorgufeny | +3.64 s Hornarbrisy Taunt 355 | Hornarbrisy | completed | 4 at Vorgufeny |
| 10 | 2 | 244.1 | Hornarbrisy | +5.16 s Vorgufeny Growl | Hornarbrisy (victim reselection runs on the 1 s threat update) | completed | 4 at Hornarbrisy |
| 11 | 2 | 280.1 | Fuselny (both tanks dead, wipe) | Taunt refused (27, dead) | Fuselny | completed | 2 (wipe) |
| 12 | 3 | 28.0 | Hornarbrisy | +5.14 s Vorgufeny Growl | Hornarbrisy | completed | 4 at Hornarbrisy |
| 13 | 3 | 64.0 | Hornarbrisy | +3.64 s Vorgufeny Growl | Vorgufeny | completed | 4 at Hornarbrisy |

Result: no taunt cancelled a cast. Seven casts with a landed taunt 1.1-3.6 s in (1, 4, 5, 6, 7, 9, 13; Taunt 355 and
Growl 6795) completed on tank A with her victim tank B; two with the taunt at 5.1 s (10, 12) completed too. Both
cancels have their cause before any taunt landed in the cast, each with the script's own
`cast 1284103 Possession Barrage failed or was interrupted` line.

Files: `barrage-table.md` (`barrage_table.py` over the Server.log), `taunt-offsets.md` (`taunt_offsets.py`),
`taunt-watch-round*.out` (the watcher's actions and console replies), `server-log-barrage-lines.txt`.

Backtrace of cancel 8 (symbolized from the trace build): `Spell::cancel` <- `Unit::SetCurrentCastSpell` <- `Spell::prepare`
(1287427) <- `spell_nekzali_essence_rend::HandleDummy` <- ... <- `VenomousAbyssBossAI::Cast` (1287426) <-
`boss_nekzali_the_soulcoiler::UpdateAI`. 1287427 is not a generic-slot spell, so `Spell::prepare` registers it as current
(Spell.cpp:3672) even though it is triggered, and `Unit::SetCurrentCastSpell` interrupts the generic Barrage cast.
