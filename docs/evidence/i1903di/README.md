# i1903di: Feast of Misery in the heal projection; Restoration and damage-dealer response (item 1903)

Base: bots c047cbdd284. Staging: `../i1903cx/den-key24.stage` as is, fresh suffixes (+24, no GM command). The parties ran the key
from its start and each was measured over its first Spirit of Hunger fight (route pull 7, spawn 11000504, in every party); a
wave was stopped once every party had had that fight. Staging at route pull 7 with the earlier pulls cleared was not done (no
stage or GM route to it without carrying run state). Reader: `spirit.py DB RUN` (its docstring names the rows).

| set | run_id | build | parties | change |
|---|---|---|---|---|
| `base-wA-spirit.md` | i1903de 4 | 2832ebcaa6a | ka-ki, ma-mi (18) | baseline |
| `w1-spirit.md` | 5 | 2ab67047735 | ra-ri (9) | projection fix + DSL, party-wide = 3 non-tank members |
| `w2-spirit.md` | 7 | 20f7e42ef73 | sa-si (9) | party-wide = 2 non-tank members |

## Projection (the code defect)

A channel in its cast time (`SPELL_STATE_PREPARING`) was handed to the cast-bar entry as its remaining channel time, so the
learned 5-tick Feast was scaled to the cast time left (about 1/3). After the cast, the Feast auras on the members (periodic
trigger of 1238725) were not in the periodic term; the channel's cast-bar entry carried them instead. Fixed: a channel's
remaining time only once it channels; enemy periodic trigger auras with a damaging trigger counted in `PeriodicDamageWithin`
and in the survival path; a channel's target that carries its aura is counted once, from the aura (`OnAura`).

| | cast bar: projected Feast a member / measured | per tick at cast bar | per tick from the aura |
|---|---|---|---|
| wave A | 0.36 (n 54) | 0.93 | not counted |
| w1 | 0.90 (n 30) | 0.90 | 0.92 |
| w2 | 0.90 (n 25) | 0.93 | 0.94 |

## Outcomes (first Spirit fight per party, medians)

| | parties | wipes | Feasts | deaths to 1238725 in the fight | healer effective /s | Chain Heal /min | Healing Wave /min | Chain Lightning /min | Riptide /min | defensives /Feast | Feint /Feast |
|---|---|---|---|---|---|---|---|---|---|---|---|
| wave A | 18 | 6 | 57 | 13 (0.72/party) | 149k | 4.5 | 3.3 | 6.8 | 9.2 | 3.09 | 0.58 |
| w1 | 9 | 3 | 31 | 5 (0.56/party) | 139k | 8.6 | 2.0 | 3.0 | 7.5 | 3.26 | 1.06 |
| w2 | 9 | 4 | 25 | 8 (0.89/party) | 154k | 14.1 | 1.8 | 2.0 | 7.6 | 3.52 | 1.12 |

Reference (Rq8vjW6TXLaMwYPA#1, whole run): Chain Heal 8.1, Healing Wave 8.6, Chain Lightning 1.6 a minute; Healing Stream Totem at
every Feast cast, Barkskin and Die by the Sword at two of four Feasts each, Feint at the first tick.

## Still open

- The projection now reads the Feast; the healer stopped spending global cooldowns on damage and casts Chain Heal at reference
  rate or above, but its effective healing a second in the fight did not rise (139-154k against 149k) and the wipes and Feast
  deaths did not fall beyond the variance of 9-party waves.
- Healing Wave stays at 1.8-2.0 a minute (reference 8.6): the new Chain Heal row ahead of the self heals takes the global
  cooldowns; the reference puts 61% of its first stand's healing on itself with Healing Wave.
- Barkskin, Survival Instincts and Die by the Sword per Feast did not rise (w2: 0.24, 0.08, 0.00): their rows read the bot's own
  `projected_loss_pct(3000)`, which `health_share`/`hits_scale` scale down (a Feral at 1.0 share, a rogue at hits_scale 0.2 seen in
  the healer's lines); not traced further.
- Deaths in the fight are mixed with route pull 4's closure (Territorial Matriarch, Thornclaw Gatherer, Keen-Eyed Striker).
