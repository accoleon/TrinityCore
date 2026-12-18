# Item 1863: deterministic recording client UI on client 12.1.7

Root tooling branch: `work/i1863-recording-ui` (root repo; worktree `stacks/active/i1863/root`).
Slice tree branch `slice/i1863`: the `.wth do` allow-list (`meterreset`, `uistate`).

## What's New cause
The panel is opened by the client's C code at login (event `OPEN_SPLASH_SCREEN`; Blizzard_SplashFrame only
draws it and calls `C_SplashScreen.AcknowledgeSplash()` in `OnShow`). The seen state is the CVar
`latestSplashScreen`: `C_CVar.GetCVarInfo('latestSplashScreen')` on Andra answered
`["99","0",false,true,false,true,false]` (value 99, default 0, stored server-side per character, secure).
`splashScreenNormal`, `splashScreenSeason` and `splashScreenBoost` read `nil` (no such CVar on 12.1.7), so
the seed's `Config.wtf` line had no effect. The 12.1.7 splash ("New in Patch 12.1.7!", textureKit 1217) has
id 99; the seed wrote 96 (the 12.1.5 splash), which is below it, so the panel opened and the acknowledge then
stored 99 (Andra: server copy `SET latestSplashScreen "96"` before, client 99 after the panel showed).
Seeding `latestSplashScreen "9999"` keeps the panel shut on 12.1.7 (Rayna, Gortrude, Amelia, Livlab: no
panel, `uistate` reads `"latestSplashScreen":"9999"`); the client compares the splash id against the CVar
and does not reset a larger value.

## Character pick
`lastCharacterIndex` is an index into the list as the client orders it (Favorites group first, then the
rest), not the `characters.slot` order (Mabel 0, Rayna 1, Andra 2 ...; the list showed Andra, Amelia,
Rayna, Chana, then Mabel, Kath), so a seeded index cannot name a character. The secure carrier
(`Blizzard_SharedXMLBase/Flags.lua`, `AllowLoad: Both`) also loads at the glue screens: its glue block
selects `WTH_PICK_NAME` on `CHARACTER_LIST_UPDATE` (`CharacterSelect.selectGuid`, `lastCharacterIndex`,
a deferred `CharacterSelect_SelectCharacter`). `launch --character NAME` writes the name into the
installed copy. The recorded `character-pick-rayna` action entered Andra at 1920x1080 (the
coordinate pick at another scale).

## Launches (acceptance)
| # | character | how | view | stills (RAW-WINDOWS.md) | `.wth do` reply |
|---|---|---|---|---|---|
| 1 | Gortrude (roster bot, its bot account -> 1) | `camera Gortrude --view raid` | raid 39/55 | t1-gortrude-raid-record-start | req=2 meterreset sessions 0; req=3 uistate pitch 55, splash 9999 |
| 2 | Amelia (client account) | `ui-seed --view party Amelia`, `launch --no-harness --character Amelia`, `enter-world`, `record start` | party 39/23 | t2-amelia-list, t2-amelia-party-record-start | req=4 meterreset sessions 0; req=5 uistate pitch 23 |
| 3 | Livlab (roster bot of a fresh `--suffix b` Twin Fangs raid, account 72 -> 1) | `camera Livlab --view raid` | raid 39/55 | t3-livlab-raid-record-start, t3-livlab-raid-later (Twin Fangs pull) | req=6 meterreset sessions 0; req=7 uistate pitch 55 |

Meter reset on a meter holding a session: after the Twin Fangs kill `uistate` read `sessions 1`; the
still before shows both windows filled, `.wth do Livlab meterreset` answered `sessions 0`, and the still
after shows both windows empty (t3-livlab-before-meterreset, t3-livlab-after-meterreset2).

## Not done / limits
- During the boss encounter `.wth do` got no reply (req=8, req=9: `no WTH reply within 30s`): the client
  does not deliver addon messages in an encounter, so `record start` must run before the pull.
- Raid view: pitch 55 at distance 39 holds the 25-player raid and the platform during the Twin Fangs pull
  (t3-livlab-raid-later); the two serpents were not both clearly in frame in the stills taken.
- The two meter windows overlap when the Damage Done list grows past seven rows (seed layout, not changed).
