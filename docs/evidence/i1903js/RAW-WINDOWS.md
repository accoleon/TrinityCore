# i1903js raw windows

Under `/home/accoleon/wowmidnight-runtime/evidence/i1903js/`.

| file | md5 | content |
|---|---|---|
| `bots-events-i1903js.sqlite.zst` | cc90a2bf5c9de83221b3d29c2d1a365d | telemetry: run_id 4 wave1, 5 wave2, 6 wave3, 7 wave4 (1 to 3 are boots without parties) |
| `build3.log` | a2c4923b21f1e5896adf3f9d545ce630 | build of 083752f91d9 |
| `build4.log` | 4b38454fa52273b8fa8cc5bb8587199f | build of ddbf25fb48a |
| `build5.log` | a771834e82913711e36abee96a640071 | build of ae446672c08 |
| `tests2.log` | 3b194848895f2ac654f0fbb07b9fe2a3 | offline tests build in the new directory |
| `tests2-run.log` | 39a5206cb40ecacde08d1663e44b3355 | its run: two planner cases failed, corrected in ddbf25fb48a |
| `tests3-run.log` | b63a82c13874689e3d7613d09881a5af | offline tests at ae446672c08 |
| `tidy2.log` | 89fe393aa20b856430ca4c510b9d8a01 | tidy gate |
| `wave1.log` | c06a7c896db53435acb8e33686f76aae | staging |
| `wave2.log` | d4b1cd27109014d91fde225332c9d16c | staging |
| `wave3.log` | 6e3feaead3cac4f536326645b1756907 | staging |
| `wave4.log` | 28836d5d50417f228391c3fca03978db | staging |
| `DBErrors.log` | 20e5cc5e8be199df06d580ee8aa2326d | last boot |

The "before" tables read i1903jg's archive (`docs/evidence/i1903jg/RAW-WINDOWS.md`, run_id 8); the retail tables read `i1903ja/work/retail.json`.
Readers take a directory with `live.sqlite` (the unpacked archive) and `r/` (heart.py and the others).
