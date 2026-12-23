# Passages, a boss's danger, and what goes on to a boss (item 1903)

Base c41805fb018. Code only: no party ran this build. "Before" are recorded archives (`RAW-WINDOWS.md`).

## 1. The hidden passage (`tables/passages.txt`)

The party's own area damage did not wake the pack. In the event order of key bb the passage is judged `woken` at 2421.155 s; Voltaic Blaze 1259101 is cast at 2421.164 s, on creatures
already awake. 2 ms before the judgement the Elemental Shaman took a tick of Seriously Sharp Seashell 1292299, an artifact of its trinket that cuts the bearer once a second for 12 s.
Shroud of Concealment's aura on a member (115834) ends on any damage, absorbed too, and is laid again only at the next half second: the shaman stood in the open 16.3 yd from the pack.
No member or summon dealt damage from the start of any of the four recorded concealed passages to its end.

- The party stands at the start until damage over time on a member has run out (`BotPassageRules::WaitsForHurt`, at most 12 s, not at all for what lasts longer). Cost over the four recorded
  passages: 0, 0, 0 and 3.3 s. The aura cannot be cancelled by its bearer (periodic damage is not a positive effect).
- Precautions no recorded passage needed: summons are passive until the passage ends, a totem whose harmful spell reaches the pack is dismissed, no movement ability under the concealment.
- Lasting areas got no rule: casts are held from the passage's start, it starts out of combat, and an area that reached a standing pack would have woken it before.

## 2. A boss's chance of a death (`tables/bosses.txt`, `tables/gathers.txt`)

Not the cause: the rows (recorded raw damage on the others is 0.70 to 1.33 of them, on the tank as its kit says), the healer's rate, spikes (they only order the targets). The cause is the
scatter. The model takes the blows of each source as scattering on their own and was fitted to packs without a boss; a boss is one source, so its whole damage counted as one scatter.
`BOSS_SCATTER` 0.40 scales it for a boss on the members beside the tank; loss the healing does not answer still counts whole.

| recorded boss pulls | with a death | expected before | after | Brier before | after |
|---|---|---|---|---|---|
| all | 15 of 47 | 33.9 | 14.5 | 0.420 | 0.224 |
| i1903mj +20 | 1 of 16 | 11.9 | 4.7 | 0.567 | 0.126 |
| i1903mj +24 | 1 of 2 | 1.7 | 0.7 | 0.304 | 0.242 |
| i1903jx +20 | 4 of 18 | 11.0 | 3.7 | 0.396 | 0.204 |
| i1903jx +24 | 6 of 8 | 7.9 | 5.0 | 0.250 | 0.268 |
| i1903ks | 3 of 3 | 1.4 | 0.4 | 0.311 | 0.740 |

Fitted on these same pulls: 0.40, 95 % 0.25 to 0.50. By group: i1903mj +20 alone 0.10, i1903jx alone 0.40 and 0.45. i1903ks (older spells, deaths at 17, 60 and 89 s) fits no reduction and is called worse than before.
Gathers without a boss: 415 recorded ones, chance unchanged to the last digit.

## 3. The last creature goes on to the boss (`tables/rumbler.txt`, `tables/carries.txt`)

Logs: 11 of 12 runs strike Sentinel of Winter with the Terra Rumbler at 17 to 61 % health; it dies 13 to 128 s later and deals 1.3 to 25.8M to the others; one death in those pulls.
The carried pack is first struck 21 to 40 s before the boss, while the Rumbler fights.

- `HitsTankOnly` is gone: `BotGatherCapacity::FitsBoss` judges alone (32 % added, 32 % for the tank).
- A carried pull whose boss can be pulled is fetched to the last creatures of a fight (`BotPrepOrders::NextBeside`), by the same projection, size and health limits as any pull brought to a fight.

| with +24 party bb, beside Sentinel of Winter | added chance | taken |
|---|---|---|
| Rumbler 45 %, 61 %, 100 % | 16, 22, 34 % | yes, yes, no |
| the pack and the Rumbler 17 %, 45 %, 61 %, 100 % | 15, 28, 35, 47 % | yes, yes, no, no |

At +20 all are taken (1 to 22 %). The scatter correction does not move the added chance; what allows the Rumbler is that the fixed refusal is gone.

## Open

- The projection has the Rumbler at 45 % dead after 16 to 25 s, the logs after 38 to 115 s: its added chance is too low by what it lives longer.
- One +24 party stands behind the +24 lines of part 3. The fetch beside a fight was compiled and read, not run or replayed.

`readers/`: `passages.py`, `bosses.py`, `carries.py` (with `project.cpp`), `same.py`. `tables/unit-cases.txt`: the four touched case files.
