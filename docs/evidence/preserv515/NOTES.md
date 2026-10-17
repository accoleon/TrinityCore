# Item 515 - why the Preservation healer runs out of power (diagnose only)

Slice slice-preserv515, Stockade (dungeon 12), all-bot party Botwarrior (tank), Furybot/Levelbot/Everard (dps),
healer = guid 152 (named **Dervis** in this DB template; the brief calls it Zenet), Evoker L30 (characters.level set offline),
`bots rotation Dervis preservation`. Instrumentation (permanent): migration `2026_10_16_02_characters_bot_fight_power2.sql`
(power_cur/power_max/power2_type/power2_cur/power2_max on `bot_fight_event`), `BotFightMgr::Snapshot` fills them,
and the `REFUSED by the core` line appends ` power T c/m power2 T c/m cost { type:amount ... }` for NO_POWER.
Also: NO_POWER refusals log once per 5 s bucket (was once per bot+spell per level, which hid every repeat).
Data: `fight-events-zenet-both-runs.tsv` (every event), `all-refusals-zenet.txt` (73 refusal lines, 67 NO_POWER),
raw Bots.log in the evidence archive (`RAW-WINDOWS.md`). Runs: run 1 (first binary, one-per-spell refusal lines), run 2/3 (5 s bucket); the party re-queues after each wipe-policy stand-down.

## Answers
- **Pool**: not the cause. `power_max` = 3870 mana on every one of the 20 Zenet fights (L10 evoker guid 3 has 1000; no native L30 evoker
  exists to compare). Costs are 73-212 mana (2-5 %), so 3870 is ample. Essence max 5. Start of the first pull in run 1: **40/3870 mana, hp 29 %** -
  Zenet was carried into the dungeon with a near-empty pool (refusals before the teleport on map 2570 read mana 2/3870 and the
  dungeon death rule revives at full mana 3 s after death: fight 2 start 3870/3870). In run 2 login mana was 3696 -> 3870 (full).
  I could not prove why run 1 started empty (saved L10 row health/power loaded after the offline level bump, or in-queue combat); that
  was a one-off start state, not what recurs.
- **Between pulls**: mana recovers (out of combat about 28/s: fight 9 end 2172 -> fight 10 start 3287 in 40 s; run 1 3493 -> 3802 in 7 s)
  but it does **not** return to full when pulls are close: run 2 start mana per fight 3810, 3798, 3798, 3870, 3839, 3157, 2688, 2487, 2237, 3287.
  Essence: ends at 0-1 in most fights and is 0-1 at the next start when the gap is short (fights 5-7).
  BotDungeonMgr has no healer power wait, so pulls start at whatever the pool holds.
- **In fight, which power is short**: **Essence, not mana**. 67 NO_POWER lines (runs 2/3), all with mana 2088-3811/3870 (>= 54 %, cost 73-136):
  364343 Echo (cost essence 2 + mana 73): 38 refusals, essence 0 (17) or 1 (21); 355913 Emerald Blossom (essence 3 + mana 136): 29, essence 0 (7), 1 (18), 2 (4).
  Zero NO_POWER refusals were mana-short in runs 2/3. In run 1's first fight (mana 2-211/3870, essence 1-4) the short power was mana (Reversion cost 85, Living Flame 85, Verdant Embrace 92,
  Spiritbloom 162, 363534 212, Emerald Blossom 136+3 ess) - 10 lines, all before the first death.
- **Regen**: essence ~1 per 4-5 s when idle (fight 8 end 2 -> fight 9 start 5 in 13 s; 0 -> 5 within ~22 s in run 1), consistent with the generic
  PowerType.db2 rate; mana out of combat ~28/s (0.7 %/s), in combat small (fight 10: 3287 -> 3000 over 127 s while casting).
- **Ladder order**: Echo is rung 23, Reversion 25, Verdant Embrace 27, Emerald Blossom 31, Living Flame 33 (ladder lines in the refusals). Echo (2 essence) and Emerald Blossom (3 essence) are the essence
  spenders and are tried first; at an essence regen of ~0.2/s the bar allows one Echo per ~10 s, so Echo then Emerald Blossom refuse for most of every fight;
  Reversion/Living Flame (mana only) were never refused with mana > 200. Cast counts per spell are not available from the log (cast-verify lines cover
  only a fraction), so "casts between refusals" is not measured.

## Per-fight table (Zenet, run 1 then run 2/3; start/end = mana/essence, d = Zenet deaths)
| fight_id | start mana | start ess | end mana | end ess | outcome | d |
|---|---|---|---|---|---|---|
| ...3271425 | 40/3870 | 3 | 53 | 1 | died | 1 |
| ...4728711 | 3870 | 5 | 3546 | 1 | won | 0 |
| ...4574606 | 3699 | 3 | 3493 | 0 | died | 1 |
| ...1914639 | 3802 | 3 | 3808 | 2 | died | 1 |
| ...7643284 | 3842 | 5 | 3854 | 3 | won | 0 |
| ...3294869 | 3870 | 5 | 3615 | 4 | died | 1 |
| ...0557853 | 3735 | 2 | 3582 | 0 | died | 1 |
| ...2015138 | 3708 | 5 | 3870 | 5 | won | 0 |
| ...9686824 | 3870 | 5 | 3175 | 1 | died | 1 |
| ...4390273 (run 2) | 3810 | 1 | 3349 | 0 | died | 1 |
| ...3750409 | 3798 | 3 | 3420 | 1 | died | 1 |
| ...9810702 | 3798 | 5 | 3837 | 5 | evaded | 0 |
| ...0296468 | 3870 | 5 | 3870 | 5 | won | 0 |
| ...8530969 | 3839 | 4 | 3133 | 0 | won | 0 |
| ...9680031 | 3157 | 0 | 3108 | 1 | evaded | 0 |
| ...5894434 | 2688 | 1 | 2484 | 0 | evaded | 0 |
| ...6380196 | 2487 | 1 | 2380 | 2 | won | 0 |
| ...0497446 | 2237 | 5 | 2172 | 5 | won | 0 |
| ...5586216 | 3287 | 5 | 3000 | 5 | won | 0 |
| ...3578323 (run 3) | 3132 | 1 | 2994 | 1 | won | 0 |
(NO_POWER per fight is not tabulated: the log lines carry no fight id/timestamp; totals above. Fight ids are the tail of the 16-digit id; full ids in the .tsv.)
Healer deaths happen at the healer's own end-of-fight hp 0-4 % with mana 3175-3615 left: the party wipes in fights where mana is NOT exhausted.

## Cause
In runs 2/3 the healer is **short of Essence, not mana**: Echo (2 essence) and Emerald Blossom (3 essence) are early ladder rungs and refuse
(67 NO_POWER lines, all with 54-98 % mana left) because essence regenerates ~1 per 4-5 s against a 5-point cap, while the party still wipes with
mana 3175-3615 unspent. Mana only ran out once, in run 1's first fight, which the healer entered at 40/3870 mana and 29 % hp (carried-in start state; not reproduced in run 2). The pool is a normal L30 pool, so the level-boost is not the cause.

## Candidate fixes (not implemented)
1. Essence gates on the essence rungs (`power(19) >= cost` before Echo/Emerald Blossom) so the ladder falls through to mana-only heals (Reversion, Living Flame, Verdant Embrace) instead of re-trying refused casts - for: all 67 refusals are essence, mana mostly >= 3000 unspent; against: needs a DSL tuning edit and verification the lower rungs actually heal (item 517: heals land on self).
2. Reorder ladder: mana heals before the essence spenders - for: Echo/EB take the first slots yet are available ~1 per 10 s; against: Echo is the best group heal when affordable.
3. Pull wait on healer power (new Bot.Dungeon.* key, gate at BotDungeonMgr gather wait :3798) - for: essence 0-1 and mana 2237-2688 at pull in fights 15-18; against: wipes occurred at full mana/essence 5 (fights 6, 9, 13), so it is not sufficient.
4. Level-boost pool fix - against: power_max is 3870 everywhere; the pool is normal.
5. Healer start-state (hp/mana full at dungeon entry) - for: run 1's first fight started 40/3870 + 29 % hp; against: seen once; the death rule already refills.
Also: the healer dies at full mana, so a power fix alone does not stop the wipes (heal efficacy 517 and empower 516 are the other open items).
