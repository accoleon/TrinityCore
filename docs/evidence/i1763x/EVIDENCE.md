# i1763x - stage property `finder_role`: a bot queues as a role apart from its spec

Slice i1763x (from bots d9f918d7eb83), binary 8d885e63f2. Stage: the default Nek'zali raid finder
reference (`docs/reference/wcl/3470-raid-finder-nekzali.stage`, vNkXcCVTYx2p8BZD#3, `finder 3316`).
Fresh bots per test (suffix d, suffix g).

- Control (`nekzali-control.stage`, no `finder_role`, bots `*d`): the raid line fails -
  `finder entry refused: its roles (3 tank, 5 healer, 17 damage queued) do not fit dungeon 3316's 2/5/18`.
- `nekzali-finder-role.stage` (the Blood Death Knight `Hororr` with `finder_role dps`, bots `*g`): the raid
  enters 3316 at once (25 members, 41 ms after the block). LFG roles (`lfg-roles-g.txt`): Dardreliamg
  (Protection Warrior) and Neshovlaeng (Guardian Druid) tank, 5 healers, 18 damage with Hororrg as Dps.
- Pull: Nek'zali killed in 192.6 s, 0 deaths (reference 141.2 s, band 141.2-176.5 s: too slow,
  `encounter-1-ref.txt`).
- Tank decisions in the run (`encounter-1-roles.txt`): tank_swap 4 (Dardreliamg 2, Neshovlaeng 2),
  taunt_return 1 (Neshovlaeng), encounter tank and tank_taunt stands only from those two, peel (taunt)
  casts 9 from those two; 0 rows name Hororrg.
- Hororrg kept Blood (spec 250; no seat respec: spec_set rows after the entry 0) and its own gear. Its pull
  casts: Death Strike 31, Heart Strike 28, Marrowrend 25, Blood Boil 32, Death and Decay 26, Dancing Rune
  Weapon 2; no Dark Command (56222), Death Grip (49576) or Gorefiend's Grasp (108199). Its event roles:
  stand_sample `melee`, tactic_kit role 4 (melee).
- encounter_player (schema 8): `queued_role` dps 18 / healer 5 / tank 2; Hororrg `role` tank (its spec),
  `queued_role` dps.

Not run live: a bot outside an LFG group taking its spec role (code path unchanged: `GetRole(Player*)` finds
no LFG group and no assignment, and `IsPartyTank`/`IsPartyHealer` fall back to the spec); `QueuePremadeRaids`
with a `finder_role` bot (the raid queue path, not the instant entry); a 5-player party with `finder_role`.
