# i1903gq: Soulcoil Barrier and the other shields, our parties against the +21 to +25 logs

Sources: party run 1 of i1903ea (run 50; +24 copies ua-uf, +20 copies ta-tf), the stored reference runs, DB2, and the staged parties of
`den-key24-four.stage` (j and k the +24 party, l with a Blood and m with a Protection Warrior tank). `out/<name>.txt` is the output of `readers/<name>.py`; the readers
load the extracts of i1903gk/i1903gl from `/tmp/gk`, `/tmp/gl`, `/tmp/gq`. Raw telemetry: `RAW-WINDOWS.md`.

| question | answer | output |
|---|---|---|
| the 165k against 79k a heavy window | 165k is 13 windows and 2 uses of the one +24 log with its healing pages cached; the other logs read 0 for missing pages | windows_healing_pages |
| re-measured on damage taken, which is complete | shields 0.22 of maximum health (+23 to +25, 45 windows), 0.13 ours +24 (124), 0.11 ours +20 (135) | windows_damage_taken |
| a member with the barrier on | 0.42 logs, 0.43 ours +24 (0.29 ours +20): the barrier is on in 40% of the windows in the logs, 23% and 28% in ours | windows_damage_taken, window_states |
| carriers, uses a minute, cap | one healer, item level 341; 0.28-0.44 logs, 0.46-0.47 ours; cap 381-442k logs, 380-432k ours | carriers, log_uses, our_uses |
| absorbed a use | 1869k logs (23 covered uses), 1517k ours +24, 1506k ours +20 | log_uses, our_uses |
| where the gap in windows comes from | the use is spent at about 30 s, before the pack is gathered; two other use rules move the share to 27% and 35% (+24), 29% and 25% (+20) from 30% and 33%: neither is better in both, no rule changed | first_uses, use_rules |

| fault | logs or DB2 | code |
|---|---|---|
| a second barrier for a member the same use has served | every covered use shields five members | `spell_item.cpp`, `soulcoil_spirits.h` |
| barriers at 0-2 s | 1.6, 2.1, 2.6, 3.1, 3.6 s (barrier_times) | `spell_item.cpp` |
| a refreshed absorb adds the full first amount | 258670 left + 386629 = 645299 (refresh_plus21); flag 0x200 adds the remaining amount | `Unit.cpp`, `SpellAuraEffects.cpp`; Ignore Pain's own sum removed |
| a creature's spell hit shortens the channel, a spirit lost a hit | 5 covered uses with such hits, all with five barriers (log_channel); 4-5% of our recorded spirits (pushed) | `Unit.cpp` |
| the pick fails the spell's sight check | - | `spell_item.cpp` |
| Condensation 1300642 never critical, gone 18 s into a 24 s Surging Totem | 39-49% critical, factor 2.13-2.16 (condensation_crits) | `spell_shaman.cpp` |

`staged-*.txt` are the staged rows (`channel.py`, `refresh.py`, `rows.py`). `out/replay.txt`: the pick, walk and refresh rules together leave the amount absorbed a
spirit unchanged (221k and 221k at +24, 229k and 230k at +20); it does not model lost spirits.
