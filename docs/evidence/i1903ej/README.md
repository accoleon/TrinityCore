# i1903ej - Arms Warrior against the +24 reference, ability by ability

Offline run. No party was staged: nothing below is a live result of the changed build beyond its boot. The reference is mplus-ref
26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA#1, +24); "4 others" are g1yVTahJpmx7ndZk#33 (+25), 8AfJQyt2FxjqMhZD#1 (+23),
KdxzMVGT7PgJZ4LW#4 (+22) and VqtQ1w4mBkYLD68A#29 (+21), the other cached Arms players whose events cover the whole fight; no other +24 one
does. Ours are the archives i1903df and i1903dg (`RAW-WINDOWS.md`), recorded before Anger Management 152278 counted once per cast.

Casts of ours inside a Bladestorm are left out of every before-number: the reference has none, and the core now refuses them
(cherry-picked commit 3fabb53c78c of `slice/i1903eh`). Damage per second is as measured and still holds them.

## Casts per minute outside Bladestorm (`rates-before.txt`)

| ability | 4-6 targets: +24 / 4 others | df / dg | 7+ targets: +24 / 4 others | df / dg |
|---|---|---|---|---|
| Execute, all | 13.8 / 11.4 | 14.0 / 13.9 | 15.5 / 13.8 | 13.8 / 13.4 |
| Cleave | 14.8 / 13.7 | 15.1 / 15.6 | 17.8 / 16.0 | 14.2 / 14.9 |
| Overpower | 12.2 / 10.1 | 10.1 / 10.6 | 11.9 / 10.5 | 7.5 / 8.9 |
| Mortal Strike | 6.7 / 7.0 | 2.9 / 2.8 | 3.6 / 6.0 | 1.3 / 1.9 |
| Colossus Smash | 1.6 / 1.9 | 3.1 / 3.5 | 2.4 / 2.4 | 5.4 / 4.8 |
| damage per second, k | 544 / 476 | 659 / 696 | 971 / 921 | 996 / 1,013 |

- The melee swing interval is the same (2.2 s), and so are the delay between two casts and the time in longer gaps (`gcd-before.txt`: p50 138 ms
  and 6% in the +24, 129-181 ms and 7-12% in the others, 139-151 ms and 8% in ours). Haste and time in reach explain no gap.
- The open point of i1903dr (Execute and Overpower rarer at 7+) compared with the reference's first 270 s, under Bloodlust. Over the whole
  fight the gap at 7+ is smaller for Execute (13.4-13.8 against 15.5 and 13.8) and stays for Overpower (7.5-8.9 against 11.9 and 10.5).
- Our Colossus Smash and Avatar come twice as often; these archives predate the Anger Management change. Their casts take the place of about
  three fillers a minute, and their uptime raises our damage per hit. This run did not separate that part from the smaller packs, so
  our damage per second at 7+ is likely to fall now that Anger Management counts once per cast.

## What was wrong

| cause | reference | ours, before | change |
|---|---|---|---|
| Fillers cast inside Bladestorm 446035 (`bladestorm-before.txt`) | none in 223 Bladestorms | 343 (df) and 522 (dg) Executes, all without damage, their Sudden Death or Rage spent; 257 and 409 Cleaves, 258 and 403 Overpowers | `Unit::IsCastingDisabledFor` (3fabb53c78c); the bot's rotation skips a rule the lock refuses and goes on to the next |
| Triggered hits inside Bladestorm | Venomfang Burst 7.53, Void Eruption 3.28, Acidbrood Scourge 1.83, Rune of Unleashed Fire 0.63 per Bladestorm | 0.00 each | a triggered cast passes the lock (3fabb53c78c); this run adds the triggered casts flagged only to hide their error |
| Bladestorm's length | first to last strike 4.50 s, ten strikes in 91% | 5.65-5.67 s | six strikes and one per Imminent Demise 445606 stack at an even hasted period; duration 6 s / haste |
| Rage of a main-hand swing (`rage-before.txt`) | 24.2-24.3, crit 26.4-26.5 | 22.7, crit 24.9 | the spec aura's 250% multiplies War Machine 262231's 10% (6.3 x 3.5 x 1.1 = 24.26); Seasoned Soldier 279423's 10% on a crit adds to War Machine's (6.3 x 3.5 x 1.2 = 26.46) |
| Mortal Strike below the Execute that costs Rage | Mortal Strike 6.7 and 3.6 a minute at 4-6 and 7+; 0.9-1.5 Executes a minute paid with Rage | 2.8-2.9 and 1.3-1.9; Execute without Reap the Storm 4.3-4.8 a minute, those inside Bladestorm included | the pack's Mortal Strike row stands ahead of both rows of the Execute that costs Rage |
| Slayer's Strike 445579 of a Cleave that killed its target | 0.92 per Cleave on 6-7 creatures | 0.63-0.72 | `StrikeTarget` falls back to another creature when the target is dead; whether this is the whole gap is not shown |

Mortal Strike against the Execute that costs Rage, the five players' own hits (`strike-value.txt`): 205 k and 209 k at 3-6 targets, 239 k and 236 k at
7+, for 30 Rage and 39-40 Rage. Overpower deals 251 k at 7+ without counting Dreadnaught, and costs none, so it stays above Mortal Strike.

## What was right

- Sudden Death 52437 (`procs-before.txt`): 1.7 a minute x haste, one per three Slayer's Strikes, one per Colossus Smash. The rule gives 9.3 a
  minute for the references and they cast 9.2 free Executes; it gives ours 9.5-9.7 and ours cast 8.2 outside
  Bladestorm; the Sudden Death spent inside it dealt no damage.
- Slayer's Strike per cast: Execute 0.21 against 0.24, Overpower 0.19 against 0.23-0.25, Mortal Strike 0.19 against 0.23-0.25.
- Overpower: 12 s recharge x haste plus Tactician's 30% per Rage ability gives 16.5 charges a minute for the references and 16.4 for ours. Both
  waste about half; Overpower is limited by its place in the row order, not by charges.
- Rage at 7+ targets: at the 130 cap in 37-60% of the references' casts and 38-46% of ours, 218-370 and 191-200 Rage lost a minute. Rage limits no
  pack cast on either side. At one target ours is lower (p50 65-67 against 89-112) at the same income (783-794 against 709-875 a minute).

## Our rows in the reference's states (`replay-before.txt`, `replay-after.txt`)

At each of the references' filler casts, the ability our rows choose there. Bladestorm's seconds hold no filler cast and are no decision.

| targets | equal choices before | after | at the references' Mortal Strikes, ours: Mortal Strike before / after | at their paid Executes, ours: paid Execute before / after |
|---|---|---|---|---|
| 3-6 | 601 of 1061 (57%) | 610 (57%) | 3% / 8% of 185 | 0% / 0% of 34 |
| 7+ | 1049 of 1649 (64%) | 1051 (64%) | 3% / 8% of 185 | 13% / 0% of 63 |

The change is small in the replay: at 82-86% of the reference's Mortal Strikes the model has Overpower ready, at 30-50% Cleave, and our rows take
those first, as SimulationCraft's `slayer_aoe` list does. The references interleave them with no state that this table shows. The replay cannot show:
- the number of Sudden Death and Collateral Damage stacks: a damage event's buff list has none, so the two-stack Execute and the
  three-stack Cleave are not told from the plain rows;
- Overpower's charges, which are modelled, not logged;
- what follows from a different choice: each state is the reference's own, so the shares are not casts per minute of ours.

The Bladestorm row stays where it is. On 3 or more targets ours is cast with Cleave ready in 11-18% of the cases against the
references' 37%, 5.6-6.2 s after Colossus Smash against 4.8 s, and after two-stack Executes, which is SimulationCraft's order. By Cleave,
less waits during our Bladestorm than during theirs; Sudden Death at that moment is not in our archives (45% up in the references).

## Not changed

- At exactly 3 targets the references play closer to their single-target order: Cleave 8.1 a minute, Mortal Strike 10.1, Heroic Strike 4.4 against our
  13.6-14.3, 4.7-4.9 and 0.8-1.0 (`low-counts-before.txt`). SimulationCraft starts `slayer_aoe` at 3 targets, as our rows do.
- Heroic Strike at 1 target 5.7 a minute against 2.6-2.8.
- Reap the Storm on a Cleave that hits 3 or more: 0.08-0.17 in the references, 0.11-0.26 in ours. The tooltip and SimulationCraft say 20% behind a
  shared cooldown, which is what our script does; no other rule was found.
- `Spell.cpp` computes the duration of any spell with a hasted period and SPELL_ATTR8_HASTE_AFFECTS_DURATION from whole periods, so it stays near its
  unhasted length. Only Bladestorm is corrected here, in its script; `slice/i1903ec` edits the lines below that block.
- The Bladestorm 50622 strike of a triggered cast, and the Mortal Strike 12294 Unhinged 386628 adds, use TRIGGERED_FULL_MASK and so pass the lock.
  This is read from `Spell::CheckCast` and `spell_warr_bladestorm_strike_unhinged`; no live line shows it.

## For the later party run

| number | before | expected | command |
|---|---|---|---|
| filler casts inside Bladestorm | 1,065 (df), 1,621 (dg) | 0 | `bladestorm.py` |
| Bladestorm, first to last strike | 5.65 s | about 4.5 s at a 2.2 s swing, ten strikes with three stacks | `bladestorm.py` |
| proc hits per Bladestorm (trinkets and rune equipped) | 0.00 | above 0 | `bladestorm.py` |
| Unhinged's Mortal Strikes | present | still present: `spells.warrior` debug line `Unhinged:` | Server.log at debug level |
| Rage of a plain main-hand swing | 22.7 / 24.9 crit | 24.2-24.3 / 26.4-26.5 | `rage.py` |
| free Executes a minute, 4+ targets | 8.2 | 9-10 | `procs.py` |
| Mortal Strike a minute outside Bladestorm, 4-6 / 7+ | 2.8 / 1.3-1.9 | higher; the references 6.7 / 3.6 | `rates.py` |
| Colossus Smash a minute, 7+ | 3.8-4.2 | toward 1.9-2.0 (Anger Management) | `rates.py` |

```
uv run --script <script>.py ARCHIVE.sqlite...        # bladestorm, rates, rage, procs, gcd, low-counts
uv run --script replay.py before|after [MIN MAX]     # the references only
uv run --script strike-value.py
tools/observe/observe <slice> check --since-boot docs/evidence/i1903ej/boot.check
```

## Checks

Build and boot at f97cc70be6a1, `boot.check` 7 of 7 (`boot-result.txt`), DBErrors.log equal to the merged base's boot (creature guids aside),
`wow-sql-migration check` verdict ok (no new migration; the generated rotation file is updated in place), 333 of 333 offline cases and the
rotation checks (`offline-tests.txt`). No offline test covers the Bladestorm script, the lock or the Rage of a swing.
