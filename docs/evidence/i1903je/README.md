# i1903je: the healer in the first gather, +24

Second 0 is the tank's collapse to the stand (reference: fight second 31). Waves of six +24 parties, the route's gathers whole, cut map.
Raw archive: `RAW-WINDOWS.md`.

**Result: the corrections do not reduce the wipes.** The complete build wiped 6 of 12 parties at this gather, waves o and p 5 of 12.

## 1. Waves

| waves | what ran | wiped | first deaths | healer dead first | tank's lowest health in the draw, % | damage to +20 / +60, M (median) | healer idle, s (median) |
|---|---|---|---|---|---|---|---|
| o, p | base | 5 of 12 (od, oe, pd, pf; pe in the draw) | healer 4, Feral 2, Arms 1, Outlaw 1, tank 1 (pe), none 3 | 4 | 17 to 63, pe dead | 111 / 286 | 7.8 |
| r | first C++ corrections | 4 of 6 (rb, rc, re, rf) | healer 2, Arms 1, Feral 1, none 2 | 2 | 22 to 39 | 123 / 315 | not re-read |
| s | + second cooldown only for a dying party | 2 of 6 (sa, sb) | healer 2, Outlaw 1, Feral 1, none 2 | 2 | 5 to 72 | 125 / 293 | 10.8 |
| t, u | + no projection spends one during the cast | 4 of 12 (tc, ua, ud; ue in the draw) | Outlaw 1, Feral 2, tank 1 and ue, none 7 | 0 | 1 to 60, ue dead | 107 / 297 | 11.2 |
| **v, w** | **complete build (+ the rotation rows)** | **6 of 12** (vd, vf, wb, wc, wd, wf) | healer 4, Arms 2, tank 2, none 4 | 4 | 35 to 69, none dead | 109 / 303 | 10.9 |

- **Waves r, s, t and u ran without the rotation rows.** The server reads rotations from the generated migration; it was not regenerated until
  433470881d3. Those waves measure the C++ corrections only: the Spirit Link spot, both Astral Shift rows and the Brewmaster rows did not run.
- v and w are the only waves of the build at the branch head. t and u are the same code without those rows. Twelve parties a side do not tell 4, 5 and 6 wipes apart.
- Damage medians leave out pe and ue, which never stood. Idle windows end at the healer's death, so an early death shortens them.
- Idle here is read with a corrected reader: a heal repeated on one target writes no cast row, only its verification, and the first reader
  counted those as gaps. The earlier "11 to 20 s" is partly that. The reference reads 7.2 s.

## 2. Causes, with counts

1. **A second Feast, which the reference does not have.** All 11 parties of o and p and all 12 of v and w had one, at +28 to +49. The Spirit of Hunger
   lives: 12.1 to 30.5M done to it by +31 in o and p, 40.3M in the reference. Not corrected here.
2. **An Effigy is alive at almost every Feast** (`feasts.txt`, hits before and after its first tick), two in vd and wf at the second. Each living one curses maximum health: wf's tank
   fell from 1.78M at +13 to 0.59M and died at +35 on it, vf's to 0.33M. Not corrected here.
3. **Group cooldowns were planned on projected loss**, so the first Feast and the arriving pack took them. Healing Tide Totem came by +8.7 in 8 of 11.
4. **Razor Dive takes a random living player** other than the Striker's victim, players without its bleed first. New dives in o and p: Feral 25, Outlaw 21, healer 18, Arms 18.
   The healer is not singled out; it stood 20 yards from the tank when hit, the others 6 to 8. Distance to the Strikers themselves was not measured.
5. **The tank's draw**: at its lowest health Celestial Infusion was ready in all 11 and no draw cast it; Fortifying Brew came at 28 to 35 % or not at all.
6. **Loose Thornclaw Gatherers** kill Arms before the stand in vd (-1.4) and vf (+2.7), the tank 39 to 72 yards away. Not corrected.

Dispels: our healer casts Purify Spirit 2 to 6 times, the references 0 or 1, almost all on Insatiable Hunger. Its effect on the Feast's size was not determined.
Earth Elemental and Ascendance are cast by neither side; the talents were not checked. Casts per party: `healer-table.txt`, each cast with target and health: `healer-casts-vw.txt`.

## 3. Corrections and what the complete build shows

| correction | in v and w |
|---|---|
| a cast on the whole party gets one cooldown as it lands, the last ready one is kept for the next, no projection spends one while it is cast | the second Feast had Spirit Link Totem or Rallying Cry fired within 6 s of it in 12 of 12, in o and p in 7 of 11 |
| Spirit Link Totem at the spot that links the lowest and the most | cast in 12 of 12; whether the spot held more members than before was not measured |
| Astral Shift waits for half health in the draw | 48, 48, 49 % in three draws, 90 % in vc |
| Astral Shift at the stand at 60 % or less | **does not hold**: cast at 68 to 91 % in six parties. The `self_deadly` row of `_kits/defend_deadly.dsl` casts it too, and the row itself passes on a member at 25 % |
| Brewmaster: Celestial Infusion and Fortifying Brew on the projection in the draw and on the walk back | Infusion in 11 of 12 draws (0 of 12 before), lowest health 35 to 69 %. The next Infusion comes at up to +9.4, before at +1.5 to +4.1: a possible cost at the stand, not tested |
| the healer keeps the stand until the tank is 20 yards away; its escape from ground is not taken for the gather walk | spot walk 17.5 s in 12 parties, 9.8 s in 11 before: no gain seen |

## 4. Wave b, ordinary map, `GatherMaxCreatures = 0`, head build, four +24

| | xa | xb | xc | xd |
|---|---|---|---|---|
| forces 134, s on the keystone clock (death penalties included) | 523 | 621 | not reached | not reached |
| deaths | 1 (+29) | 7, wiped +323 to +335 | 6, wiped +447 to +471 | 5, wiped +341 to +355 |

Three of four wiped; wave q of i1903iw had one of four. Where on the route they wiped was not read. Forces 134 as route pull 12's end is that set's inference.

## 5. Remaining

- The Spirit of Hunger's and the Effigies' life (causes 1 and 2) before more healer work: the healer's second Feast exists only because of them.
- The Astral Shift row at the stand; the Infusion the draw takes from the stand; the loose Gatherers on Arms; wave b's wipes.
- The next party run must show: one Feast by +31 or no Effigy through the second, the tank's maximum health above 1.2M to +40, and the wipes over more than twelve parties a side.
