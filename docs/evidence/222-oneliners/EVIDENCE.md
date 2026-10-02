# Roadmap item 222 — the three remaining RoleplayCore one-liners

Slice `222-oneliners`, branch `slice/222-oneliners`, worktree
`stacks/active/222-oneliners/tree`, base revision `bots` @ `97eb4b7380`.

Binary under test (banner of the final, all-three-edits build):

```
TrinityCore rev. 97eb4b738055+ 2026-10-02 13:36:01 -0700 (slice/222-oneliners branch) (Linux, x86_64, Release, Static)
```

The `+` marks the dirty worktree carrying the three edits. The two pre-existing
neighbours of this item were already landed and were **not** touched: #1
`GetRedirectedContentTuningId` (roadmap item 237, in `bots` at this base, so the
redirect resolves by *bit index* in this slice) and #2 ranged-penalty `castTime > 0`
(upstream commit `8b54039f30`).

## The three changes

`git -C stacks/active/222-oneliners/tree diff --stat`

```
 src/server/game/Entities/Player/PlayerTaxi.cpp | 16 ++++++++++++++++
 src/server/game/Quests/QuestDef.cpp            |  3 ++-
 src/server/game/Spells/Auras/SpellAuras.cpp    |  2 +-
 3 files changed, 19 insertions(+), 2 deletions(-)
```

1. **`PlayerTaxi::InitTaxiNodesForLevel`** — the `switch (race)` that seeds the
   "race specific initial known nodes" gains the 8 Alliance allied races in the
   Alliance case and the 8 Horde allied races in the Horde case
   (`RACE_VOID_ELF … RACE_HARANIR_ALLIANCE` / `RACE_NIGHTBORNE … RACE_HARANIR_HORDE`,
   all present in `src/server/game/Miscellaneous/RaceMask.h`). The node lists are
   unchanged; only labels were added.

2. **`Aura::HandleAuraSpecificMods` (`SPELLFAMILY_ROGUE`, "Remove Vanish on stealth
   remove")** — `if (GetId() == 1784)` becomes `if (GetId() == 1784 || GetId() == 115191)`
   so both Vanish spell ids clear the rogue stealth aura.

3. **`Quest::XPValue`** — the redirected ContentTuning is resolved before the
   `QuestXpMultiplier` is read:

   ```diff
   -        uint32 xp = questXp->Difficulty[xpDifficulty];
   -        if (ContentTuningEntry const* contentTuning = sContentTuningStore.LookupEntry(contentTuningId))
   +        uint32 xp = questXp->Difficulty[xpDifficulty];
   +        uint32 redirectedContentTuningId = sDB2Manager.GetRedirectedContentTuningId(contentTuningId, player->m_playerData->CtrOptions->ConditionalFlags);
   +        if (ContentTuningEntry const* contentTuning = sContentTuningStore.LookupEntry(redirectedContentTuningId))
                xp = xp * contentTuning->QuestXpMultiplier;
   ```

## Build and boot

`./stack.sh build 222-oneliners` (incremental, `-j28`), final state:

```
[100%] Linking CXX executable ../../../bin/Release/bin/worldserver
[100%] Built target worldserver
build: 1s
worldserver: deployed to wow-222-oneliners-worldserver (49M)
=== Restarting wow-222-oneliners-worldserver ===
wow-222-oneliners-worldserver ready again after 11s
```

`op=logs grep="World initialized|Assertion|assert|Missing name|did not match dbc|does not exist in DBC" match=tail`:

```
World initialized in 0 minutes 9 seconds
```

(No `Assertion`, no `Missing name`; the only other matches of the alternation are the
five pre-existing `did not match dbc effect data` script warnings that this tree logs
on every boot — quoted in the raw log, not a regression.) `op=status` reports
`bots online: 2`, no crash-loop.

## #3 — allied-race taxi nodes: observable, A/B on one slice

House recipe: **one slice, one source file reverted between arms**, everything else
identical. The population is `PlayerTaxi::InitTaxiNodesForLevel`, reached both from
`Player::Create` (a new character) and `Player::LoadFromDB` (every login), so a
freshly created allied-race character records the result in `characters.taximask`.

### Arm A — the fix *removed* (only the `PlayerTaxi.cpp` hunk reverted), rebuilt

```
.bots create Taxpre 52 13
Bot 'Taxpre': gave 4 bag(s) item 240161 (38 slots each); inventory free slots 111 -> 163
Created character 'Taxpre' (Player-1-0000002B) on account 39 (create mode Normal/racial start)
Created bot 'Taxpre' (guid Player-1-0000002B) on game account 2#37.
```

### Arm B — the fix present, rebuilt (race 52 = `RACE_DRACTHYR_ALLIANCE`, class 13, level 10)

```
.bots create Taxpost 52 13
Bot 'Taxpost': gave 4 bag(s) item 240161 (38 slots each); inventory free slots 111 -> 163
Created character 'Taxpost' (Player-1-0000002A) on account 38 (create mode Normal/racial start)
Created bot 'Taxpost' (guid Player-1-0000002A) on game account 2#36.
```

### Read the persisted mask (per-word nonzero `taximask`)

```sql
SELECT t.name, x.i AS word,
       CAST(SUBSTRING_INDEX(SUBSTRING_INDEX(t.taximask,' ',x.i+1),' ',-1) AS UNSIGNED) AS value
FROM characters t JOIN (recursive 0..255) x
WHERE t.name IN ('Taxpost','Taxpre') HAVING value > 0;
```

Raw output:

```
name	word	value
Taxpost	77	140
Taxpost	73	16
Taxpost	72	32
Taxpost	57	1
Taxpost	56	128
Taxpost	12	8
Taxpost	11	32
Taxpost	6	1
Taxpost	3	6
Taxpost	0	34
Taxpre	12	8
```

`TaxiMask` is a byte array (bit `b` of word `w` = node `w*8 + b + 1`); decoding the two
rows:

| arm | race | level | nodes known |
|---|---|---|---|
| A — fix reverted (`Taxpre`) | 52 Dracthyr | 10 | **100** (new-continent starting mask) — nothing else |
| B — fix present (`Taxpost`) | 52 Dracthyr | 10 | 2 Stormwind, 6 Ironforge, 26 Lor'danel, 27 Rut'theran Village, 49 Moonglade (A), 94 The Exodar, 100 new-continent, 456 Dolanaar, 457 Darnassus, 582 Goldshire, 589 Eastvale Logging Camp, 619 Kharanos, 620 Gol'Bolar Quarry, 624 Azure Watch |

Word decode for arm B: `0=34`→bits 1,5 = nodes 2,6; `3=6`→bits 1,2 = nodes 26,27;
`6=1`→node 49; `11=32`→node 94; `12=8`→node 100; `56=128`→node 456; `57=1`→node 457;
`72=32`→node 582; `73=16`→node 589; `77=140`→bits 2,3,7 = nodes 619,620,624.

Corroboration from the pre-existing template row: `Kath` (race 52, level 10, created by
the live pre-fix binary) carries `taximask` with word 12 = 8 only, i.e. node 100 — the
same single node arm A produced. **A Dracthyr (and every allied race) now receives the
capitals/hubs; before the change the switch matched no case for race 52 and the race
block was a no-op.**

## #7 — quest XP inside a Chromie timeline: no reachable data witness, not observable

`Quest::XPValue` reads `QuestXpMultiplier` from the resolved ContentTuning, and the only
thing the resolution changes is *which* ContentTuning row supplies that one float. The
witness search is therefore "does the redirect land on a row with a different
`QuestXpMultiplier`?".

The reachable redirect set is fixed by the flag word: `Player::SetChromieTimeConditionalFlags`
writes **bit 0 only**, so `GetRedirectedContentTuningId` can only fire on children with
`RedirectEnum == 0`. Scan over the client's `ConditionalContentTuning`/`ContentTuning`
(`PYTHONPATH=dev-tools/wowdb2 python3`, the repository's own reader):

```
ConditionalContentTuning rows: 2554
reachable under the Chromie flag word (bit 0) = RedirectEnum==0 children: 638
distinct QuestXpMultiplier of parents referenced by enum0 children: Counter({1.0: 638})
distinct QuestXpMultiplier of their redirect targets: Counter({1.0: 638})
reachable redirects where QuestXpMultiplier(parent) != QuestXpMultiplier(target): 0
ALL reachable-under-any-single-word-flag divergences (fire only for bits the server never sets): 9
  example: [(2677, 16, 65536, 2874), (2677, 17, 131072, 2883), (2677, 18, 262144, 2802)]
```

Every one of the 638 redirects a Chromie flag can trigger lands on a `QuestXpMultiplier`
of `1.0`, exactly the parent's `1.0` (e.g. the item-237 witness parents: `18 → 1796`,
`44 → 1744`, all multiplier `1.0`). The 9 divergences in the table exist only at
`RedirectEnum` 16-27, whose bits the server never sets. **Therefore the granted quest XP
is unchanged by this edit with today's client data, and there is no consumer to
observe** — stated plainly rather than generalised. The edit is still the fork's shape
and keeps the multiplier lookups on the same resolved row as `Player::GetQuestLevel`
(which already redirects), so it is a correctness alignment, not a behaviour change
measurable on this data set. The page that *is* observable (the redirect itself resolving
`3011 → 1796` under the flag) is item 237's A/B, already landed = this function's input.

## #4 — Vanish aura removal: not directly observable

Removing Vanish (`1784`) or its second id (`115191`) is what triggers the
`SPELLFAMILY_ROGUE` branch that strips the rogue stealth family aura
`flag128(0x0000800, …)` from the target. There is no console command, DB row, or bot
path in this slice that casts Vanish and then observes the stealth removal: the branch
runs inside `Aura::HandleAuraSpecificMods` during aura removal, reachable only from a
live rogue aura transition (client or scripted cast). It was **not** exercised. The
change's support is the code path itself (branch at
`src/server/game/Spells/Auras/SpellAuras.cpp:1545-1548`) plus the clean incremental
compile and the boot above:

```
[ 75%] Building CXX object src/server/game/CMakeFiles/game.dir/Entities/Player/PlayerTaxi.cpp.o
...
[100%] Built target worldserver
```

Stated plainly: a compile + boot proof, not a behavioural observation.
