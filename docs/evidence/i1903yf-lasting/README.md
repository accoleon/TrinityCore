# A lasting effect on a member, and a kick order on a stair

Den of Nalorakk +21, map 2825, parties of log-22980036's group. Base `1e8a2ecc96b`. Raw windows: `RAW-WINDOWS.md`.

## Spectral Slash 1255577 (Garnokirf, Arms Warrior)

- Damage: the logs' unmitigated tick is 425598 at +20 and 622782 at +24, so about 468K at +21; ours is 444822 after 5 % reduction. Seven ticks, 0 to 12 s, a
  second touch adds a stack, nobody dispels it: the server is right. Every logged touch: `tables/logs-slash.txt` (36 logs, 12 touches in 10).
- The Warrior touched three times within 1.4 s. Its second tick was 890K.
- No order: a tick has no timeline entry, so a death by ticks alone counted as no ability's (`StayingByAbility` false), and the Paladin's Blessing of
  Protection, which stops physical damage only, counted as cover. Blessing of Sacrifice was ready. Defensive Stance failed twice as `SPELL_MISS_IMMUNE` under
  Blessing of Protection, since the core took it for a negative spell.
- Touch: Charge 100 from the rotation row ran through an Echo. The gate for ways through touch creatures asked for a charge effect that Charge 100 lacks. The walk
  itself went round.

## Arc Lightning 1297778 (Sindakirm, Subtlety Rogue)

- Blind 2094 stopped the first cast. The Death Knight's Blood Plague broke it in the same millisecond, and the Mystic began a new Arc Lightning 90 ms later.
- The Rogue had the order for that one, 4.0 yd off on the flat and 3.8 yd below: 5.5 yd in three dimensions, past the reach of 5. Its stand was reckoned on the flat,
  so it stood still until the deadline.
- `StopsUnderWay` holds only for Capacitor Totem and played no part here. It could keep a kick off a cast that ends shortly after a stop that failed: corrected.

## Waves

| wave | build | parties | what |
|---|---|---|---|
| 1 | `6e88add3534` | 14 at Nalorakk (w), 14 at the stairs (z) | first round; touches put members out of the Onslaught barrier |
| 2 | `58248db1dca` | 28 at Nalorakk (u, t) | corrected touches |
| 3 | `12e0de722ae` | 14 at Nalorakk (v), 14 at the stairs (y) | next defensive beside a standing one; a kicker asked again |
| 4 | `109b90fa61a` | 28 at Nalorakk (x, s) | next defensive after a forecast that counts the last |

`wave3.stage` was first played with the tags w and z: the server stopped 100 s after staging, and nothing of that run is counted.
Each wave has its struck members in `tables/wN-struck.txt` and its Arc Lightnings in `tables/wN-arcs.txt`.

## Results

| wave | struck | died within 16 s | Nalorakk | Arc Lightnings begun / completed | completed with an interrupt ready in reach |
|---|---|---|---|---|---|
| 1 | 51 | 10 | 13 kills, 1 wipe | 136 / 3 | 0 |
| 2 | 57 | 5 | 28 kills | 68 / 4 | 1 (Mogruntf: refused as too far, then arrived; not asked again) |
| 3 | 53 | 13 | 12 kills, 4 wipes | 147 / 10 | 0 |
| 4 | 85 | 17 | 28 kills | 76 / 5 | 0 |

The rows of kills and wipes count pulls. In waves 2 and 4 the Nalorakk parties met the stairs' packs too. In waves 3 and 4 the members near a completed cast stood 31 yd
and more from the Mystic.

Deaths of wave 4 by the last blow:

- Overwhelming Onslaught 1297793 out of the barrier, Echoing Maul 1242887, or a creature's swing: 14. Eleven of these blows took more than the member's whole health. The touches put
  members beside Echoes without regard for what lands there next, and the Onslaught began seconds later. Mogrunse (Echoing Maul, 762K at 72 % health) had Blessing of
  Sacrifice ready.
- Spectral Slash: 3. Menvarxk's tick came 25 ms after an Onslaught hit of 1.25M. Mogrunxl had nothing usable, since Lay on Hands was barred by Forbearance of a Blessing of Protection 19 s before. Mabredasf, the Paladin, had
  Divine Shield ready: 0.8 s before the fatal tick it healed a member at 91 % with Word of Glory, and the global cooldown held Divine Shield until 0.8 s after the death.
  **Open**: its own death was reckoned as healed by its next heal, which then went to another member.

Deaths that led to a rule: Mireldatd (wave 2, Cloak of Shadows and Evasion ready under Feint), Mireldavf (wave 3, Cloak of Shadows ready one second after Evasion). No Rogue
died in wave 4, where Cloak of Shadows went as the last answer five times. Morvikvb (wave 3) was the last member of a wipe, which lets go on purpose.

What is spent, against the logs (seconds after the touch):

| ours | logs |
|---|---|
| Defensive Stance +0.0 to +0.2 | Survival Instincts +5 (Feral) |
| Divine Protection +0.2 to +0.3 | Barkskin +5 (Restoration Druid) |
| Feint +0.2 to +0.4, Evasion +1, Cloak of Shadows +1.8 to +2.0 | Blur +4 (Devourer) |
| Blessing of Sacrifice +0.2 to +3.1, one at +11.1 | Ironbark +9, Healing Tide Totem +9 |

Ours go earlier. The logs hold 12 touches only, one of them fatal at the third tick (Arcane Mage, +20).

## Not proved

- The touches are staged: they show the answers, not how often a run touches an Echo. The Charge gate and Defensive Stance's sign have no unit test (both need spell data).
- Why the Paladin's rotation read a physical aura on the Warrior when it cast Blessing of Protection is not explained.
- No full key was run, so the cost of the additional defensives in later fights is not measured.
