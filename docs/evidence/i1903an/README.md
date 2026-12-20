# i1903an: trash kill priority as guide data, planned by the instance controller's target lane (item 1903)

Base: 4640dc8aab9 (the slice's start). One staged copy (`den-key2.stage`, i1903ai's +2 party, `--suffix a`), telemetry run_id 2,
stopped after keystone route pull 13 (no boss pull). Raw window: `RAW-WINDOWS.md`.

## Reference (`kill_first.py`, read offline from the Warcraft Logs response cache)

Four logged runs: Rq8vjW6TXLaMwYPA#1 (+24), d1NM4LWtKX8nfkAP#15 (+2), 2G3CADVbzPkTR1YM#22 (+10), g1yVTahJpmx7ndZk#33.

- `effigy.txt` (`kill_first.py --summon 245567,1238760,1238801`): Starvation Effigy 245567 is summoned by Spirit of Hunger's
  1238760 cast; Insatiable Hunger 1238801 is a 6.0 s cast (begincast -> cast). Pooled over 20 Effigies: first party damage
  0.9 s after the summon (median), dead 9.4 s after it (median; 2.6-14.0 s, one left alive 57 s in 2G3C), 0-1 completed
  casts (median 1). In the big pulls (10-18 targets) the Effigy takes 2-12% of the party's damage (cleave); in small ones
  (2-4 targets) up to 37%, single-target players 0.25-0.59 of their own damage. Healers seldom hit it (Shaman 0.00-0.27).
- `kill-first-scan.txt`: every enemy entry, median delay to the first party hit, lifetime, share of party damage in its
  first 3 s. `kill-first-short-lived.txt`: the short-lived summons and their summoners:
  Volatile Totem 272074 (Loa Speaker Nanea 1309925) 0-3 s; Magma Totem 248666 (Ruthless Totemcaller 1246820, Bonded
  Beasttamer 1246847) 1.4-3.7 s; Glacial Tomb 246591 (Avatar of Determination 1241463) 1.7-6.4 s median; Fractured
  Shivercore 244759 (Sentinel of Winter 1235783) 5-16 s; Voidbound Emissary 229537 (the Xal'atath's Guile affix, only in
  the +10 log) 4.1 s - not listed: it is an affix add of every dungeon, not Den of Nalorakk trash.

| entry | creature | summoner (spell) | reference life | guide priority |
|---|---|---|---|---|
| 245567 | Starvation Effigy | Spirit of Hunger (1238760) | 9.4 s median from summon, 0-1 casts | 0 |
| 272074 | Volatile Totem | Loa Speaker Nanea (1309925) | 0-3 s | 1 |
| 248666 | Magma Totem | Ruthless Totemcaller (1246820), Bonded Beasttamer (1246847) | 1.4-3.7 s | 2 |
| 246591 | Glacial Tomb | Avatar of Determination (1241463), on a player | 1.7-6.4 s | 3 |
| 244759 | Fractured Shivercore | Sentinel of Winter (1235783) | 5-16 s | 4 |

## Design

- Guide word `kill_first ENTRY [ENTRY...] | comment` (guide level; priority = order across the lines), compiled into
  `characters.bot_dungeon_kill_first` (`map_id, idx, entry, comment`). Root-main part: `root-main-kill-first.patch`
  (compiler, tests, README, Den guide lines; `git apply --check` ok against root main 8a41e377; 114 compiler tests pass).
- `BotInstanceController::LoadKillFirst` loads the table at world init and on `.bots navlinks reload`;
  `KillFirstEntries()` gives the controller's map's list.
- `BotAI::PlanTargetOrders` (the controller's target lane): with no encounter policy engaged, a party's snapshot holds the
  kill-first creatures within 150 yd that fight it (in combat with a member, or summoned by one: the Glacial Tomb) as
  priority adds ranked by the guide; `Party::Trash`. `BotTargetPlan::Plan` gives every damage dealer a focus order on
  the first (lowest rank, then summoned first); the tank only when it tanks nothing else (its `Tanking` on trash is any
  other attacker it holds); healers are not ordered on trash. No creature left: the party leaves the snapshot and its
  orders close. The bots execute the orders through the existing `RunTargetOrder` / `ResolvePartyAssistTarget`.
- `tests/game/BotTargetOrders.cpp`: "on trash the dealers kill the first kill-first creature, the tank keeps the pack,
  the healers heal" - not built here (the slice build has `TRINITY_BUILD_TESTING=0`).

## Check (`effigy-orders.txt`, `effigy_orders.py`)

After (i1903an, +2): four Effigies; the lane ordered Outlaw, Arms and Feral onto each 0.1-0.4 s after its engage (3.6 s
for the second of two alive at once, ordered when the first died), first damage 0.8-6.1 s after the engage, killed in
1.5, 2.2, 7.3, 7.9 s (median 4.7 s; reference 9.4 s median from the summon). One Insatiable Hunger completed (the third
Effigy, 6.0 s after its engage, 5 members, curse expired undispelled after 29 s); the fourth's cast was cut by its death.
Tank and healer got no order. 0 deaths, 0 wipes.

Before (i1903ai run 3, no kill_first): +2 Effigies killed in 2.2, 51.7, 21.0, 5.1, 2.5, 1.4, 1.5 s; +24 in 7.7, 5.6,
21.7 s and one alive at the wipe.

## Open

- The orders reached the Effigies by the three melee dealers only (the party has no ranged dealer); a ranged-first
  split was not needed for this roster and is not implemented.
- The other four kill_first entries were not met in this run (no Nanea trial, Totemcaller, Avatar or Sentinel pull reached).
- During a boss without an encounter block (The Hoardmonger, Sentinel of Winter) the trash path applies, so the Fractured
  Shivercore line takes effect there; not measured.
