# i1903dh - The Hoardmonger at +24: fidelity, bellow defensives, wipe recovery

Readers: `hoard.py DB SERVER_LOG RUN_ID SINCE_MS UNTIL_MS` (pulls, deaths by spell and party, damage per hit, boss
casts, recovery death calls); `ref_hits.py` (retail per-hit damage from `wcl-ref events`).

- `ref-hits-k24.txt`: retail +24 per hit (10 kills). Ravenous Bellow hit median 731k, max 1.07M (unmitigated); Spoiled
  Supplies 530k. Ours: Bellow 1.0-1.19M unmitigated, Spoiled Supplies 532k mean. Cadence 40 s, 5 targets: no boss defect.
- `wave-a.txt`: full key, build 4af7583 (corpse hold + bellow raid_cooldown windows).
- `wave-c.txt`: boss-staged (`.bots atboss <tank> 10 6` after the keystone start: the trash before The Hoardmonger killed,
  the six offerings gathered through the instance script's SetData(10, n)), build 00e36329517 (raid cooldown held until
  the plan reads the boss). Nine +24 parties (na-ni) and one +2 (nj); the wave ends after each party's first wipe and
  its re-pull.
- `den-of-nalorakk.guide.patch`: the guide's two `raid_cooldown` lines (root guide not editable from a slice).
- Stage files: `atboss-c.stage`, `logout-waves.stage`, `logout-c.stage`.

| | i1903dd | wave A (full key) | wave C (boss-staged) |
|---|---|---|---|
| pulls / kills | 20 / - | 20 / 1 (+2) | 24 / 1 (+2, 34.1 s) |
| encounter open > 300 s | 12 of 20 (541-661 s) | 0 (max 128 s) | 0 (max 157 s) |
| boss-fight deaths | 361 | 93 | 109 |
| Ravenous Bellow deaths | - | 39 | 47 (42 at the second bellow, 50 s) |
| Spoiled Supplies deaths | - | 22 | 39 (19 at 30 s, 12 at 70 s) |

Wave C: Spirit Link Totem at the first bellow (4.5 s) and Healing Tide Totem at the second (46 s) in 19 of 24 pulls;
4 pulls still fire Healing Tide Totem from an own row at 4-5 s. Rallying Cry is ordered by the reactive group_deadly
window at 16-17 s (23 of 24), Survival Instincts (21) and Die by the Sword (16) fire at 20-25 s: the second bellow
lands with them spent. The reference uses Rallying Cry, Survival Instincts and Healing Tide Totem at the second bellow.
