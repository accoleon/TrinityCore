# i1903bi: Brewmaster sustain at the route pull 10 stand, +24 (item 1903)

Base: slice/i1903bg 503f2242d99 (guide lust, Challenger's Might for neutral creatures, Matriarch damage, gather stand), linear.
Staging: `den-key24.stage` (copy of `../i1903ai/den-key24.stage`; from wave 2 the Brewmaster also carries Concentrated
Silvermoon Health Potion 271884, the reference tank's potion) and `den-key2.stage` (+2), concurrent copies per wave
(`./stack.sh stage i1903bi <file> --suffix X`), no GM command after the stage.
Readers: `stand_table.py DB RUN SUFFIX` (route pull 10 = guide chain 21, from 10 s before the stand to the tank's death:
per-second tank health, damage after armor (`orig`), staggered, health removed, healing received; damage by source,
healing received by spell, absorbs by aura, the tank's and healer's casts, purifies and cooldown rows),
`../i1903bg/run_summary.py DB RUN SUFFIX` (gathers, deaths, The Hoardmonger). Reference: `../i1903bb/ref-table.txt`,
`$RUNTIME_ROOT/evidence/i1903bb/ref-Rq8vjW6TXLaMwYPA-windows.json.zst`.

| wave | run_id | build | +24 parties | +2 party |
|---|---|---|---|---|
| before | i1903bg run 8 | 45cbb1ca75d | q s (`before-i1903bg-w5-stand-*.txt`) | - |
| 1 | 4 | 63667355317 (Anvil and Stave, pull_gather, purify banking, Niuzao/Fortifying Brew at the stand) | a b c | d |
| 2 | 5 | 6cf88b0d0b5 (Fortifying Brew projection row waits for the stand; potion in the stage) | e f g | h |
