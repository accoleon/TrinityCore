# i1716rd2: Restoration Druid Swiftmend target, Keeper Rejuvenation, feral rows (raid finder Nek'zali 3470)

Slice i1716rd2 on slice/i1716kg 29ca3023d4 (+ f01a7e574a). Four concurrent 25-player copies (stage files of kg's q-b q-c p-d p-e, names
re-suffixed ra rb rc rd): encounters 1 (ra, 136.7 s), 2 (rb, 142.4 s), 4 (rc, 143.8 s), 3 (rd, 142.1 s), all kills, 0 deaths. rdruid2.check.

## Causes
1. Swiftmend rows used `party_member` (tank or lowest-health member): the pick carried no own heal over time -> TARGET_AURASTATE.
   Now `first(party_members, hp_pct <= N and (has_my_aura(774) or has_my_aura(8936) or has_my_aura(48438)))`; new gate `has_my_aura(id)`
   (element's aura cast by the bot itself; BotRotationMgr.cpp G_HasMyAura, dsl_vocab.py).
2. Keeper rule: Rejuvenation on a member at or below 90% without an own Rejuvenation, only while Swiftmend is ready and no injured member
   carries an own heal over time (the reference's Rejuvenation precedes its Swiftmend by one global cooldown: 20.6/21.5 s, 49.8/51.1 s, 64.1/65.4 s).
3. Shred/Ferocious Bite/Rip/Rake/Thrash/Swipe rows ("no member at or below 90 percent" damage rows of 105_restoration.dsl) get `group_members <= 5`.
   Resto druid casts of 5221/22568 in these four pulls: 0 (encounter_spell kind cast, event rotation cast*).

## Per druid (casts per minute, ours / reference; reference Keeper = Resto#14, Wildstalker = Resto#18 of YrXcwT3CxzbGtPQg#1)
Reference: Keeper Swiftmend 1.54 (4), Rejuvenation 1.92 (5; Germination aside); Wildstalker Swiftmend 1.92 (5), Rejuvenation 16.9 (44).
| copy | Breltok Swiftmend | Breltok Rejuv | Bezeik Swiftmend | Bezeik Rejuv | Breltok raw/eff | Bezeik raw/eff |
|---|---|---|---|---|---|---|
| ra enc1 | 5 = 2.19 (1.42x) | 5 = 2.19 (1.14x) | 7 = 3.07 (1.60x) | 21 = 9.2 (0.54x) | 0.92 / 1.28 | 0.99 / 1.22 |
| rb enc2 | 6 = 2.53 (1.64x) | 2 = 0.84 (0.44x) | 5 = 2.11 (1.10x) | 34 = 14.3 (0.85x) | 1.04 / 1.33 | 0.92 / 1.50 |
| rc enc4 | 4 = 1.67 (1.08x) | 3 = 1.25 (0.65x) | 7 = 2.92 (1.52x) | 26 = 10.8 (0.64x) | 0.75 / 0.91 | 0.93 / 1.26 |
| rd enc3 | 4 = 1.69 (1.10x) | 6 = 2.53 (1.32x) | 5 = 2.11 (1.10x) | 26 = 11.0 (0.65x) | 0.94 / 1.18 | 0.99 / 1.21 |
Swiftmend aura-state failures: 0 (Bots.log and event table). Swiftmend refusals left: out of range / line of sight, 1-4 per Breltok copy.
Pooled Breltok Rejuvenation 16 casts in 570 s = 1.68/min (0.88x). Raw: Breltok median 0.93, worst 0.75 (rc, below 0.8); Bezeik 0.92-0.99.
Failing: rb Breltok Rejuvenation 0.44x (2 casts), rc Breltok raw 0.75.
