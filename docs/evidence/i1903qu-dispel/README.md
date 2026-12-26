# Dispels barred by targeting interference, and what takes a deadly dispel's time

Seven +20 logs, four older sets of ours (44 keys) and one wave of 12 parties (`set.stage`, 900 s each) on revision 98780ad87db1.
The later commit 6ecde70b2823 (a deadly dispel no longer breaks an ordered Divine Hymn) is built and unit-tested, not played.

| | logs | ours before | wave | table |
|---|---|---|---|---|
| Cryo Surge, start to dispel: median, 90th percentile (s) | 1.62, 3.80 | 0.83, 4.49 | 0.65, 4.13 | `log-times`, `orders-*` |
| Cryo Surges that stood over 4 s, of those with the healer's cure recovering | 14 of 86, 12 | 85 of 544, 64 | 29 of 188, 24 | `stood-*` |
| dispel orders worth 40 % or more of the bearer's health | | 1263 | 277 | `failed-*` |
| ... refused or expired | | about 77 | 4 | `failed-*` |
| ... of those by a heal for a timed blow, by interference | | about 31, 8 | 1, 0 | `failed-*` |
| healer and another member on two sides of the cloud, s a pair: median, longest | 1.9, 19.4 | 2.0, 41.5 | 4.0, 17.0 | `cloud-logs`, `sides-*` |
| keys without a death in the window | | 9 of 12 (i1903qi) | 8 of 12 | `deaths-*` |

- The cloud as the cause of the fatal aura of set i1903qi: proven by position (`sides-before.txt`). The healer stood inside at 10 to 11 yd of the Squall, the
  bearer outside at 12 to 15 yd.
- 8 of 1263 orders were barred before. At that rate 277 orders hold fewer than two, so 0 in the wave does not prove the rule. Two crossing walks
  ran: one ended in a dispel 1.9 s after the aura began, the other aura ended by itself after 0.3 s.
- The one `busy` refusal (i7 597 s) had an ordered Healing Tide Totem on the global cooldown, not interference.
- The new rule broke an ordered Divine Hymn with 2.9 s left (i1 228 s). Nobody died; 6ecde70b2823 corrects it.
- What is left over 4 s is the cure's 8 s recovery, as in the logs. The first deaths are in `before-first-deaths.txt`.

The Winter Squall's targeting aura 1309951 is hidden from combat logs: the damage aura 1309964 of the same area stands for it. `member_aura` now records it.
