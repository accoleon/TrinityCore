# item 790 - per-bot death memory, opening-prerequisite gate (slice-790)

Staging (GM only, no DB writes): slice pool off (`Bot.AutoLogin.Min = 0`, `Max = 0` in the slice's
bots.conf), other bots parked with `.bots logout`; `.bots login Draven|Phillip` (Human warriors, cursors
near the end of Human Starter: 183/185 and 174/185, levels 5 and 4); `.bots create Vexwarlock 1 9`
(fresh Human warlock); `.bots create Gatecheck 1 1` + `.bots teleport Gatecheck -1944.5 -11873.7 49.3983 530`
while parked (no cursor), so its first selection runs the on-map pass on map 530.

- `acceptance.check` / `acceptance.result.txt`: 7 PASS, 2 FAIL (the warlock never finished Human Starter:
  it loops at step 131, quest 28812 objective_no_credit; see the hand-back's Blockers).
- The slice still holds the Elwynn `step_kills_bot` rows for Human warrior and warlock; both warriors
  chain Human Starter -> Elwynn Forest (1-70) (`next_chain`), no `ledger records as killing bots` line.
- Gatecheck: `refuses guide '...Bloodmyst Isle (1-70)': its opening quest 9625 is blocked by prerequisite
  9623, which the guide does not contain`, then selects Azuremyst Isle.
