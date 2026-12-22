# i1903hp: The Hoardmonger at +24, damage until the first death (item 1903)

Base `slice/i1903hh` bdadaafff63. Map 2825, boss 241812. Staging: `../i1903gh/den-key24.stage` (suffixes `pa`..`ph`, `qa`..`qh`), then
`atboss-p.stage` / `atboss-q.stage`; each party was logged out after its first pull. Reference: mplus-ref 26582959 (237 s).

## Result

The kills are more, the boss does not die 20 to 40 s sooner. Every pull still met the bellow at about 250 s or ended before it.

| wave | build | kills | first death (median, counted as in `pull_summary.py`) | boss health at 200 s (median) |
|---|---|---|---|---|
| i1903he 1 / 2 | 4f97f733ee9 / f5ab16541a0 | 4 of 8 (275-357 s) / 3 of 8 (267-294 s) | not compared | not compared |
| i1903hh 1 | 173acfc39ec | 3 of 8: 263, 269, 334 s | 215 s, boss 19 percent | 23.3 |
| i1903hh 2 | e38cfa0d6e45 | 2 of 8: 272, 302 s | 203.5 s, boss 25.5 percent | 26.9 |
| i1903hp 1 | b301136b7e8 | 5 of 8: 263, 265, 270, 299, 300 s | 226 s, boss 15 percent | 23.1 |
| i1903hp 2 | 268735e72a5 | 5 of 8: 262, 265, 267, 274, 280 s | 218 s, boss 14.5 percent | 21.3 |

Eight pulls a build are counts, not rates. The two waves did not start equal: wave 1 began with the new database's empty learned damage table, wave 2 with
the table wave 1 filled. `boss-health.txt` has the health at 60, 120, 160 and 200 s.

## Damage on the boss until the first death (`dps_compare.py`, thousand a second, ours / reference)

| member | before (16 pulls) | wave 1 | wave 2 |
|---|---|---|---|
| Brewmaster | 90 / 111 | 104 / 111 | 103 / 111 |
| Restoration | 19 / 22 | 19 / 23 | 20 / 23 |
| Arms | 231 / 259 | 224 / 259 | 234 / 259 |
| Outlaw | 200 / 206 | 204 / 207 | 208 / 206 |
| Feral | 191 / 228 | 188 / 228 | 192 / 229 |

- A reflected throw's damage reaches the boss but has no `Combat.damage.done` row of the warrior: ours is missing from the Arms row (about 745k a
  reflection), the reference's 16k a second is in it.
- Mortal Strike 10 against 19 casts a minute is the recording: the log writes the triggered strikes as casts. Hits a minute are 18.4 and 18.7.
- Bloodlust is not cast at this boss by the reference. Potions: ours at the pull, the reference's at 66 to 99 s, one each. Not changed.

## Causes and changes

| cause | reading before | change | reading after (wave 1, wave 2) |
|---|---|---|---|
| the boss stands where it leapt: the script attacks the victim before its hold ends, so `AttackStart` starts no chase | tank over 6 yd off its edge in 14-26 percent of readings, 14-26 swings a minute (reference 27.3) | `boss_the_hoardmonger.cpp` starts the chase when the hold ends | 9-16 percent, 28-31 swings a minute |
| Loaded Dice 256171 never came: Adrenaline Rush is a melee-class spell and procs as 0x10, the `spell_proc` row had 0x400 | 0 applications | `2026_12_21_17_...` row 256170: 0x410 | applied after each Adrenaline Rush; Triple Threat up at 19, then 38 percent (reference 89 percent of hits) |
| Spell Reflection was spent on bellows and recovering at the throws | 36 of 78 volleys reflected | gate `reflectable_throw_ms`, two Arms rows | 36 of 43, 36 of 42 |
| the pull started while the Feral used the Warding Incense 200 yd away; its cooldowns went out on the way | 4 of 8 pulls of i1903hh's wave 2 | the countdown waits up to 35 s for a member over 45 yd away (`BotPrePull::AwaitsMember`); the Feral's cooldowns need the target within 10 yd | 2 and 2 pulls waited; every member within 45 yd of the tank at all 16 pulls |
| the warrior left Defensive Stance as the boss began a bellow, and could not take it back | left within 5 s before the hit at 10 of 109 bellows | wave 1's row (`raid_damage_ms`, which loses the hit as its cast begins) made it worse; wave 2 adds `party_hit_ms(60)` | 11 of 55, then 0 of 54 (`stance-at-bellows.txt`) |
| the upgraded Slam (Heroic Strike) ran out in the execute phase | wave 1: 21 of 63 ran out | SimulationCraft's `slayer_execute` order | wave 2: 0 of 103; Arms after 120 s 212k, then 242k (reference 252k) |
| the Feral dies to the second or third throw of a burst in Cat Form | 3 of 7 first deaths of wave 1; Bear Form followed 7 of 46 throws that left it at 62 percent or less | Bear Form row in a burst | **does not work**: 7 of 42, one first death (qh, 242 s). See Open 1 |

## The totems (task 3)

Healing Stream or Stormstream Totem from -1.2 to +2 s of the bellow: 26 of 87 bellows in i1903hh's waves (`totems-before.txt`), 27 of 48 and 27 of 47 here.
The later bellows (5 to 7) often have none: the totems are recovering.

## Bellows 6 and 7 (task 4, `late_bellows-*.txt`)

- Brewmaster: Celestial Infusion and Expel Harm are ready; it does not die to a bellow there. Not changed.
- Restoration: Astral Shift (90 s) covers bellow 4 or 6, not both. Nothing else is ready.
- Arms: Die by the Sword covers bellow 4 and is back for 7. Defensive Stance was free and unused: changed above.
- Outlaw: Feint stands at nearly every one. Evasion and Cloak of Shadows were left unused; neither is shown to lower a bellow.
- Feral: Bear Form stands; Barkskin and often Frenzied Regeneration are recovering. **Open**: see the next section.

## Open

1. The Feral's Bear Form row (`throw_bears-wave1.txt`, `throw_bears-wave2.txt`) hardly fires. `CollectThrowWindows` builds the windows from the throws still to come and
   drops a burst with one throw left, so `reflectable_throw_ms` reads about 2200 after the first throw and the next cycle's burst after the second. The dispel row
   (Remove Corruption 2782), which stands above, also takes the global cooldown (qh, 1.2 s before its death). A fix: keep a burst on the board from its first to its last throw (a
   field of `BotCooldownBoard` beside `ThrowWindows`, whose other readers need the throws left), answer 0 for it, and keep the dispel row back there. It puts the Feral
   in Bear Form about five times a pull, so its cost in damage needs a wave; both waves of this task were used, and it is not written.
2. The Feral is the first death at bellow 6 in 3 of 8 pulls of wave 2 and at bellow 7 in one (`wave2-first-deaths.txt`): the hit leaves it at 25 to 50 percent and the bellow's bleed
   (about 190k a second) finishes it. Barkskin was spent 9 to 17 s before, mostly on the throws at 192 s (`barkskin-wave2.txt`: the row on two members' projected loss
   and the health row), Frenzied Regeneration too. A row that keeps both for a bellow inside their cooldown makes sense once Bear Form answers the throws (1).
3. The Feral's damage (about 37k a second behind) did not move. After 120 s it casts fewer Shreds and Ravages than the reference; Bear Form costs some of it.
4. Restoration dies to two throws in a row (2 of 8 first deaths in wave 2). The draw is settled, Astral Shift is kept for the bellow.

## For the merge

Rotation rows changed:
- `71_arms.dsl`: both Spell Reflection 23920 rows; the Battle Stance 386164 row (`pack_stacked(8, 60)`); in the part for one and two targets a new Heroic Strike 1464 row above
  Bladestorm, the Execute 163201 row (Rage over 40 outside Sudden Death), a new Execute row after Overpower. The rows for three and more targets are as before.
- `103_feral.dsl`: Tiger's Fury 5217, Incarnation 102543, Berserk 106951, damage potion, trinket (range); Bear Form 5487 in a burst, the `noop` that keeps it, the Fluid Form
  Rake 1822 row and the Cat Form 768 row.
- `2026_12_18_01_characters_bot_rotation_generated.sql` and `2026_11_14_02_characters_bot_boss_event_cast.sql` are generated: regenerate them after the merge.

`configs/bots.d/bots.conf` of this slice also got five keys the base reads and live's file lacks: `Bot.Dungeon.ForcesLeaveOut = 0`, `GatherMaxCreatures = 0`,
`KeystoneForces = 1`, `OverlapPullYards = 80`, `WalkOnLeftoverSeconds = 4`. This branch adds no key.

## What the next party run must show

- After Open 1 and 2 are fixed: Bear Form after most throws that leave the Feral low (now 7 of 42), Barkskin or Frenzied Regeneration ready at bellow 6.
- A full keystone: the countdown's wait ends as the member arrives, and no boss waits the whole 35 s (`Group.pull.prepull` `waits_for_member`).
- Other fights with throws that can be reflected: the warrior's two Spell Reflection rows. Only this boss was run.
