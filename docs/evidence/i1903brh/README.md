# Group 26218741: healer in the second gather, Hoardmonger absorbs, ridge draw against the storm

- `den-of-nalorakk.guide.patch`: for the root repo's `dungeon_guides/den-of-nalorakk.guide`; route pull 12 leaves pull chain 20090. Not compiled to SQL here.
- `second-gather-healing.txt`, `second-gather-mana.txt`: `tools/mplus-compare/mplus-compare healing|mana --ref run:26218741 --ours
  i1903zax-set22/bots-events.sqlite.zst --party af,aj,an,ab --window gather:2 --before 5 --after 60`. `mana` counts verified casts only: the
  heals ordered against a blow (`Combat.rotation.blow_heal`) have no such row, so our Healing Wave, Riptide and Chain Heal counts are too low.
- `hoardmonger-healing.txt`, `hoardmonger-uses.txt`: `healing` and `uses` of the same parties, `--window boss:241812`.
