# Raw windows of the i1712t set

Archived under `stacks/evidence-archive-2026-12-15/docs/evidence/i1712t/`.

| file | md5 | bytes | what |
|---|---|---|---|
| `bots-events.sqlite` | bb5a67e79403f7c45fb1fdb1665cfeb6 | 994504704 | the slice's bot event log (`sqlite3 .backup`): encounters 1-26, the source of every `telemetry` output and `windows.py` / `carriers.py` / `loss.py` / `why.py` table |
| `Server-before.log` | 1d7eec8699b752ed4c6f186c8420e74e | 6228470 | before build 5b4190a378: encounters 1-3, the `[3421 t=...]` boss script lines |
| `Server-after1.log` | 7c1ad7f0850058818a6b6a5d5c73c6ed | 6261913 | bb2e1d05a9: encounters 4-6 |
| `Server-after2-nekzali2.log` | 950d722270c7571562db6e7408764758 | 8266180 | ef80715e53: encounters 7-11 |
| `Server-after3-nekzali3.log` | 7326f6cf96c17bf9ff2c9a45c10a25c7 | 8088513 | 0754bd0c7e: encounters 12-16 |
| `Server-after4-nekzali4.log` | 08b2b33b4a487bff6051039e8569443d | 8060148 | 1e2d3d0dad: encounters 17-21 |
| `Server-nekzali-base.log` | 8951a12a8703fe295fcce604ff418c8f | 4762318 | base source: encounters 22-23 |
| `Server-final.log` | 1cd3d5b175ab639f14ad4e270051f159 | 6216289 | 1e9005c0c5 (code of 0754bd0c7e): encounters 24-26 |
| `before-wave.stage.out` | 7312b73b185611d5480515349813eb81 | | the before wave's stage result |
| `after-wave.stage.out` | b6654994ded844270aab28d7158bdacc | | after1 wave (18 flask lines failed: base names) |
| `after-flasks.stage.out` | feaabdcf5a00625c0459b3a153c2b899 | | after1 wave's flasks, given by name |
| `after2-wave.stage.out` | 764ba4a00bdf806559f125e5b2f29bbc | | after2 wave |
| `after3-wave.stage.out` | cfe0f3746b779f607355fddc69ec08a0 | | after3 wave |
| `after4-wave.stage.out` | 3f19c76fc9ab768e0cbf4ec8dbb22998 | | after4 wave |
| `final-wave.stage.out` | c2e5d119501c328c5527666c14bfd4fe | | final wave |
| `nekzali-wave.stage.out` | fcf995c0b80b7694fce1883ede5563e4 | | Nek'zali on ef80715e53 |
| `nekzali3-wave.stage.out` | bfed0c773eb4c26080f27f220d2489c5 | | Nek'zali on 0754bd0c7e |
| `nekzali4-wave.stage.out` | 649c826a589983527a66cc0b09c90233 | | Nek'zali on 1e2d3d0dad |
| `nekzali-base-wave.stage.out` | aeefcc0b48845d02632731c1fd250c4d | | Nek'zali on the base source |
| `park-*.stage.out` | see `md5sum` in the archive | | each wave's logout |
