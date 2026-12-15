# Item 1712: Demonology Diabolist and guardian spell modifiers on The Twin Fangs (3421, raid finder) against vNkXcCVTYx2p8BZD#1

Slice `i1712q`, base bots 8716ef91ce. Each wave is three raids at once (vNkX twice + YrXcwT3CxzbGtPQg#6, `finder 3316` +
`cleared 3470` + `worldstate 31740 5`), composed by `mkwave.py` (two-letter suffixes); the final wave added two Nek'zali raids
(`3470-raid-finder-nekzali.stage`, YrXcwT3CxzbGtPQg#1). Each wave's bots were logged out (`park-*.stage`) before the next
restart. `Logger.spells.dmgcalc` (own DmgCalc.log) and `Logger.spells.warlock=2` in the slice config only.

| wave | build | pulls |
|---|---|---|
| before | 8716ef91ce | 1 2 3 |
| after | e11193b2ca (Diabolist, guardian spell modifiers, Tyrant haste) | 4 5 6 |
| final | 2e867affdf (+ Ruination strikes, Wicked Cleave refit, Tyrant leap) | 7 8 9; Nek'zali 10 11 |
| final2 | 02dbac001c (leap removed) | 12 13 14 |

Files: `pulls.txt`, `demonology-abilities.txt` (per player k/s, hits/min, per hit, crit %, casts/min), telemetry per pull
`*-enc*.txt|json` (`telemetry encounter N --ref`), `final.check` / `final-check.txt` (11/11 pass on the final boot).

## Causes and fixes

- Guardians never took their owner's spell modifiers: `WorldObject::GetSpellModOwner` (Object.cpp) returned the owner for
  pets, totems and hunter companions only. Abyssal Dominion 429581 effect 0 (+70 % Burning Cleave 1264093), the 12.1 two-piece
  1296573 (+10 % Fel Firebolt), Imp-erator 416230 (+15 % Fel Firebolt crit) name demon spells by class mask. Fix: a player's
  guardian takes its owner's modifiers; DmgCalc now logs guardian hits.
- Diabolist had no script: Diabolic Ritual cycle (Hand of Gul'dan spends start/shorten rituals 431944/432815/432816, expiry
  grants Demonic Art, the next Hand of Gul'dan summons Overlord 428571 / Mother of Chaos 428565 / Pit Lord 434400), Overlord AI
  (Charge 432113 -> Wicked Cleave 432120, attack power 1.12 x owner spell power, fitted), Mother of Chaos AI (Chaos Salvo 432569
  ticks fire 432592), Secrets of the Coven -> Infernal Bolt 433891/434506, Ruination 433885/434635 (strikes the cast's target:
  434636's enemy implicit target has no unit at a dropped destination; 3 Wild Imps), Abyssal Dominion 456323 for the Tyrant's
  duration, Gloom of Nathreza 429899 (+15 % Hand of Gul'dan per shard), Cloven Souls 434424, rotation lines for Ruination and
  Infernal Bolt.
- Demonic Tyrant 250289 swung every 2.0 s (BaseAttackTime 0 -> default): it now swings at its owner's spell haste.
- A leap to the Tyrant's first target (final wave) cut Burning Cleave to 5.8 hits/min: removed (02dbac001c).

## Demonology per ability (k/s, hits/min, per hit) - retail Warlock-Demonology#14 248 k/s

| ability | retail | before | after | final2 |
|---|---|---|---|---|
| Fel Firebolt 104318 | 63.1 (imps of both kinds) | 29.5, 452, 3.9k | 65.2, 672, 5.8k | 58.8, 609, 5.8k |
| Burning Cleave 1264093 | 31.3, 34.5, 54.5k | 6.8, 13.3, 30.7k | 19.5, 17.4, 67.2k | 13.8, 12.5, 66.3k |
| Wicked Cleave 432120 | 7.3, 3.7, 117.3k | 0 | 6.1, 1.6, 233k | 4.0, 1.8, 134k |
| Ruination 434636 | 6.9, 2.6, 157.5k | 0 | 0 (cast, no hit) | 2.2, 1.3, 98k |
| Infernal Bolt 434506 | 6.6, 1.5, 263.7k | 0 | 1.7, 0.5, 185k | 1.8, 0.4, 238k |
| Chaos Salvo 432596 | 2.5, 46.4, 3.2k | 0 | 1.9, 29.5, 3.8k | 1.9, 30.8, 3.7k |
| Hand of Gul'dan 86040 | 9.8, 33.0, 17.9k | 2.8, 20.1, 8.4k | 4.3, 20.0, 12.9k | 4.2, 20.3, 12.4k |
| Isolated Implosion 1306077 | 13.2, 16.9, 47.0k | 3.3, 5.3, 37.8k | 3.7, 5.4, 41.0k | 3.9, 6.2, 38.0k |
| total per player | 248 | 64.0 | 125.6 | 113.7 (final 129.5) |

## Open, by damage lost

1. Hand of Gul'dan spends 1 Soul Shard a cast (Diabolic Ritual debug `shards 1`); retail spends 3. Fewer shards per cast means
   fewer imps, fewer Diabolist cycles (Overlord 0.8/min vs retail 1.6/min) and less Gloom of Nathreza: a rotation gate
   (`power(7) >= 10`) and shard income.
2. Burning Cleave 12.5-17.4 hits/min vs 34.5: the Tyrant walks to the bosses (retail's first hit lands 1.2 s after the summon).
3. Dreadbite 271971 (retail 8.9 k/s) has no source; Diabolic Oculi 1268709 / Looks That Kill (retail ~7 k/s) not done.
