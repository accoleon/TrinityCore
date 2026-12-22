# Restoration Shaman, Arms, Feral and Outlaw against their guides

Base `026c51b5bed`. `tables.md` holds one table per guide (every named spell, every mechanic sentence in our words, verdict, path:line), written by
`mktab.py`. "earlier audit" there is `docs/evidence/i1903jk/table.md`.

| guide | spells | by script | from data | missing | wrong |
|---|---|---|---|---|---|
| Restoration Shaman | 51 | 36 | 8 | 6, all added | 1, corrected |
| Arms Warrior | 28 | 23 | 3 | 1, added | 1, corrected |
| Feral Druid | 30 | 25 | 3 | 1, added | 1, reported (Chomp) |
| Outlaw Rogue | 18 | 15 | 3 | 0 | 0 |

A verdict without a measured line below rests on the script and data being read, or on the earlier audit, not on a new measurement.

## Corrections and what the server showed

| mechanic | before | after, measured here |
|---|---|---|
| Resurgence 16196 | 1 / 0.6 / 0.25 % of maximum mana | 2271 / 1362 / 567 of 283920 (0.8 / 0.48 / 0.2 %); the reference Shaman's log has 2271 / 1363 / 568. Base 2839 / 1703 / 709 |
| Flow of the Tides 382039 | Riptide stayed, no bonus | 17 casts consumed Riptide, mean hit 64451 against 50938 without (+27 %, crits and jumps mixed) |
| Downpour 462486 | no grant, no button | pull `cn`: 11 casts, 10 of them at two rains, 55 heals, mean 69242 |
| Farseer Ancestors 443450 | none for Restoration | dummies: 11 Ancestor Chain Heals gave 55 heals, 8 departures gave 8 Hydrobubbles, 12 s Ancestors, 16 s with Heed My Call |
| Demolish 436358 | a channel without a strike | strikes at 0 / 0.14-0.17 / 0.89-0.93 s, the last on all four dummies (`proof-colossus.txt`) |
| Colossal Might 429634 | any melee ability granted a stack | the two channels carry 440989 at +30 % and +50 % on every strike; the stacks behind them were not logged |
| Wrecked 447513 | (a first version gave 10 % a stack: second strike +31 % at three) | the strikes' own multiplier moves 1.053 to 1.065 within a Demolish |
| Coiled to Spring 449537 | 449538 never granted | 12 of 28 Primal Wrath hits, 3 of 4 Ferocious Bites and their Ravage hits carry 449538 at +10 % (`Tuflashore`; `Tuflashorf` 20 of 28, 1 of 5) |

Not measured on their own: Hydrobubble's decay, the Intellect of Ancestral Influence, Mystic Knowledge, Routine Communication's rate, and the Colossus talents
Decimator, Celeritous Conclusion, Cut to the Bone, Tide of Battle, Arterial Bleed, One Against Many and Veteran Vitality. They are written from the client data and
the logs, and the boot validates them.

The dummy proof of the two Warriors and Ferals: one Warrior of the two (`Tretrarreisf`) did almost nothing in its window, so Demolish rests on one bot and two channels.

## The Hoardmonger at +24, twelve first pulls a build

Stage `docs/evidence/i1903ea/den-key24.stage`. b = base; c = every Restoration change here and a party Chain Heal row starting at three hurt members instead of
two (later withdrawn); d = the final code and rows. `wave-{b,c,d}.txt` (c also lists `cm` Farseer, `cn` Downpour, `co` Flow of the Tides, not counted), `mana-split.txt`.

| | b, base | c, with the row | d, final |
|---|---|---|---|
| kills | 11 | 9 | 11 |
| kills with no death | 7 | 7 | 9 |
| deaths | 11 | 19 | 8 |
| kill time, median | 286 s | 278 s | 277 s |
| lowest health of a killing pull before a death, median | 4 % | 11 % | 11 % |
| healer's effective healing a minute, first 234 s | 13.50 M | 13.58 M | 13.60 M |
| Resurgence a minute | 38.9 k | 30.9 k | 32.1 k |
| Chain Heal mana a minute | 71.6 k | 60.8 k | 60.1 k |
| healer's mana at 234 s, median | 54 k | 44 k | 44 k |

- One wave cannot separate 11 from 9 kills. No loss against the base is seen in d; no gain is claimed.
- **The correct Resurgence costs the healer about 7 to 8 k mana a minute.** The mana budget answers with fewer Chain Heals, and 44 k instead of 54 k is left. This
  widens the known gap to the reference Shaman (215 to 260 k held); it does not close it.
- **The Chain Heal row was withdrawn**: c and d spend and heal the same, so the row did nothing measurable. The reasons for it (the guide's three targets; 8 of the
  reference's 16 paid Chain Heals at four or five hurt members) stand, but no staged gain does.
- Restoration rows that stay changed: two Downpour rows, and `not has_aura(462488)` on the six rain rows. They act only with talent 462486; our parties' build
  does not take it. Its evidence is one pull (`cn`, a kill in 288 s).
- The Flow of the Tides pull (`co`) and the Farseer pull (`cm`) wiped, at 219 and 206 s. One pull each says nothing on the builds' strength.

## Findings, not changed

- Chomp 1244258: controller 1244292 applies 1244393 below 30 % energy; 1244393 has no duration, so the 2 s after energy rises again never end and Chomp stays
  usable. No logged Feral of nine takes it.
- A Chain Heal's jumps can land on a summon (an Ancestor, Niuzao) instead of a player.
- A party's Restoration bot does not hold Stormstream Totem for hurt members; the evidence for a row is thin.
- Stormstream 1267093 is +30 % in the client data (guide: 40 %); Routine Communication 15 % (QuestionablyEpic: 20 %). The data's values are used.
- A Feral bot entering a dummy fight can Prowl, leave combat and stay idle until the next pull command (`Tuflashore`, result "evade" after 1.3 s).
- `2026_12_18_01_characters_bot_rotation_generated.sql` holds every spec's rows, so a merge with another rotation change needs it generated again.

`mktab.py` reads scratch extracts of the client data under `/tmp/i1903kj`; it documents how the table was made and does not run alone.
