# The Hoardmonger at +24: why the bellows killed our parties (item 1903)

Waves of eight +24 parties put at the boss (`den-key24.stage --suffix`, `atboss*.stage`), one pull each. `compare-waves.txt` is the table.

| file | what |
|---|---|
| `ref-bellows.txt`, `ours-run50.txt`, `ours-*.txt` | every bellow member by member: retail kills, the real keys, the waves |
| `compare-waves.txt`, `pulls-*.txt`, `health-before.txt` | first deaths, raid cooldowns and health per bellow, each build |
| `ref-supplies.txt`, `ours-supplies-change4.txt` | Spoiled Supplies hits per member |
| `healing-share.txt`, `healing-received-change4.txt` | healing a member receives in the 10 s after a bellow |
| `ready-at-pull-run50.txt` | cooldowns ready at the boss pull of a real key |
| `press-times-run50.txt` | when the defensives and raid cooldowns were pressed against the hit |

Findings
- The bellow, its bleed and Spoiled Supplies hit as in the retail kills.
- A defensive order was refused as on cooldown when its fire time had just passed (`BotDefensivePlan::ReadyByFire`).
- Spells with charges read as ready while recovering (`BotRotationDetail::ReadyInMs`).
- A raid cooldown rule's window counts from the cast's end; the plan and the guide counted it from the start.
- The tank, sent to a Rotten Mushroom, was chased back to the boss by the run's own chase: the untouched mushroom's Putrid Burst
  took 700-900k from everybody seconds before a bellow. A soak claim refuses every chase but the kick.
- The first bellow took Healing Tide Totem because the plan counted 5 percent of maximum health a second as healing; members receive 9-17.

Second round (changes 5 to 7: `party-table.txt`, `first-deaths-change*.txt`, `bellow-cooldowns-change*.txt`)
- The members' own two-minute defensives answer bellows 1, 4 and 7, raid cooldowns the others.
- Bonespike Slam's cone was projected on all five members (`slam-projection.txt`); the false alarm spent cooldowns kept for the bellows.
- An accepted raid cooldown order let the healer cast its other raid cooldown in the same window.
- Bear Form gave no Rage (17057), so Frenzied Regeneration was never cast in it.
- The melee chase walked through Bonespikes: 20k damage a second before, 5k after (`taken-by-ability.txt`).
- A kept defensive was spent on low health with no hit to come, right after the last Spoiled Supplies throw.
- Urns: Bladestorm refuses the offering click (`urn-refusals.txt`); a countdown on the still immune boss left the run idle.
- Open: bellow 6 has a raid cooldown in 1 of 8 parties. `next-bellow6.diff.txt` holds the two causes' fix: compiled and unit
  tested, not built into a server, no wave.

Limits: change 1's parties fought about 3 min of trash first; the learned damage table was empty in the base wave only; three
parties (one in change 3, two in change 4) never fought the boss, which was still immune when their countdown ended.
