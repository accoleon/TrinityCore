# Retail raid finder talent builds (The Venomous Abyss, Warcraft Logs difficulty 1)

Sample: the characterRankings fights of every encounter of zone 53 at difficulty 1 (3 pages per encounter), each
fight's playerDetails talentTree, one row per character (its latest sampled kill): 133 fights, 3146 characters.
`talent_census.py` reads them through the stage-library client and cache; `raw/players.tsv` is the per-character
export string (no names). A build is the most common identical export string of the spec; Augmentation has no
repeated build, so its row is the sampled build agreeing with the most per-node modal choices (74 of 75 nodes).
Every string decodes in BotTalentMgr at load (82 ranks, no problem field) and is the spec's `<name>-default` row in
`2026_12_08_15_characters_bot_talent_retail_lfr_builds.sql`.

| spec id | class | spec | hero tree | players with the build | sample | share | distinct builds | export string |
|---|---|---|---|---|---|---|---|---|
| 62 | Mage | Arcane | Sunfury | 29 | 185 | 16% | 102 | `C4DAAAAAAAAAAAAAAAAAAAAAAYGGLzMzswMDamZGAAAGAwMz0sssMDAgNAAAzMDbWmxMLzYMzMzMswMmZmBAYAAAGgZGwMAYYmZA` |
| 63 | Mage | Fire | Sunfury | 2 | 27 | 7% | 25 | `C8DAAAAAAAAAAAAAAAAAAAAAAMzwYZmZmFMzIzMzMAAAGAwMz0sstNDAwmZmx2MzMzYDAAAAALmZmZAAgZMmZmZMzsMAMzAMGwMMGA` |
| 64 | Mage | Frost | Spellslinger | 8 | 89 | 9% | 79 | `CAEAAAAAAAAAAAAAAAAAAAAAAYGGLzMzsMmZmYmZGzMzMziZmZMjZAAAgZmZWWmZaDAAAAAA2AYbZMzMDmthxMsAAAwMbAzADYGMMA` |
| 65 | Paladin | Holy | Herald of the Sun | 33 | 134 | 25% | 86 | `CEEAAAAAAAAAAAAAAAAAAAAAAAAAALAwMAAw2MzMjZMzYxYmZYZwMLmpJGGzMDjZLDADYYDsxyMmZZ2mZmtGAAAgFAYzwYGzwMAAmZYGjhB` |
| 70 | Paladin | Retribution | Herald of the Sun | 44 | 278 | 16% | 176 | `CYEAAAAAAAAAAAAAAAAAAAAAAAAAAAwoZbbmZWGzMzAAAAAAYmyYGmZsNmthZ2mxYMGmxCbAYWmtZmZrBAAAWAMAYMDDMjZmNgZmhxMGMA` |
| 71 | Warrior | Arms | Slayer | 15 | 125 | 12% | 77 | `CcEAAAAAAAAAAAAAAAAAAAAAAgZmZmFzYmZGAAAghphxYmZzMzMzYmxMDAAAAgxyMDMhxy2AbgBMDTgZwGYmhhBzyMbDwMDAmhBA` |
| 72 | Warrior | Fury | Slayer | 5 | 80 | 6% | 68 | `CgEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAgGDjxMzmZmZmZmZMzMzMzYmlZMmZMbmZmBAAixy2ALgBMDTgZYDYmZzAAAMzwYWGYwYA` |
| 102 | Druid | Balance | Elune's Chosen | 9 | 95 | 10% | 78 | `CYGAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAWoMbNjxMDwsMzMzMYYGjZWmhxMWYZmlZGjZ2wAgx2yMDGz2AYCAAAwiZmZmBbGGjZAAMzglBA` |
| 103 | Druid | Feral | Druid of the Claw | 3 | 53 | 6% | 51 | `CcGAAAAAAAAAAAAAAAAAAAAAAAAAAAAwghxYmZmxsxDsMz2MzMmZGAAAAWCmNYMzomxswMzMGzMDAAAAAAgBAAAQzsMLzMzAAWAzMALmZYAAAMzGGA` |
| 105 | Druid | Restoration | Wildstalker | 9 | 103 | 9% | 81 | `CkGAAAAAAAAAAAAAAAAAAAAAAYMmZZmZMzMmthZwsZsNmBAAAAAAAAAAbDa2YMNzY4BMLzMzMDDzAAAAAAAAAAAAAwsNzSz2Mb2YMzMYGY0MAAzMAMA` |
| 251 | DeathKnight | Frost | Deathbringer | 6 | 65 | 9% | 53 | `CsPAAAAAAAAAAAAAAAAAAAAAAMAzMMjZAz2MzMzMLzMjMjxYYmxgZmZmZmZmZAAAAAAAAAYMbDMgFwywEYsgZGzMDMAMMzAMzgB` |
| 252 | DeathKnight | Unholy | San'layn | 5 | 64 | 8% | 54 | `CwPAAAAAAAAAAAAAAAAAAAAAAAwMjZMDDz2MzMTjZmxYGDAAAAAAAAzDMMGAsMDzsZmxMzYgBmxiGLbA2GsBgZAMzMzMmBzMYmZMA` |
| 253 | Hunter | BeastMastery | Pack Leader | 14 | 286 | 5% | 206 | `C0PAAAAAAAAAAAAAAAAAAAAAAAMmxwCsBzwQDbAAYGPwMzsMzwMzMjZGMzYmhZGzMzYbmZYMDLDNDAAAAAAAAmHYMzAmZDAzCYbAYA` |
| 254 | Hunter | Marksmanship | Sentinel | 3 | 85 | 4% | 78 | `C4PAAAAAAAAAAAAAAAAAAAAAAwCMwMGNWGAzgNAAAAAAAAwMmxMLmxMzYGMmmxgx2yMzMzMzMzswMLDmBAAMmZGDgZstBDwGzsNjB` |
| 255 | Hunter | Survival | Sentinel | 2 | 12 | 17% | 11 | `C8PAAAAAAAAAAAAAAAAAAAAAAMWgBmxoxyAYGw2MzMzMjZbeAAAAAAAzYmZGbzYMjZYZMNDAAAwAAjllZGLYmZ8AjxAwM2AjxMzmBA` |
| 256 | Priest | Discipline | Voidweaver | 5 | 35 | 14% | 26 | `CAQAAAAAAAAAAAAAAAAAAAAAAADsMmxyYmBzgZbmtZmZmZmBAAAAAAAAAgZYZGMzMDzwMgpZamBzMAAAz2stAGbGAAGjZGDzMYmBjgB` |
| 257 | Priest | Holy | Oracle | 13 | 127 | 10% | 90 | `CEQAAAAAAAAAAAAAAAAAAAAAAADAAAAAAYBmZWGzMmZMMDzsMzYGAAAAzYWmBzMzwMMDgZqBwMbYIMmlBYMwiZmZBgZMGjhZGgZmZgB` |
| 258 | Priest | Shadow | Archon | 7 | 72 | 10% | 59 | `CIQAAAAAAAAAAAAAAAAAAAAAAMMDDAAAAAAAAAAAAmZxMmZbmxMz2MGzw2MzYmZGbIzYxMNAzAMzmZY2MAkxYBAzMgxMzMmNmZbZAmBDA` |
| 259 | Rogue | Assassination | Fatebound | 4 | 51 | 8% | 43 | `CMQAAAAAAAAAAAAAAAAAAAAAAYmlZmFDAAAAAAzygtZAAAAAAttNzMzMzMGLzMzsNzyMz8AmxMjxMmZMGADsAzY0YWAsNgNDAmZmhPA` |
| 260 | Rogue | Outlaw | Trickster | 2 | 22 | 9% | 21 | `CQQAAAAAAAAAAAAAAAAAAAAAAAgx2MMzMmZmtZmZmZMmF4BmZbaZw2MAAAAAAbbzMzwMzMziZmZbAAAAYmBAjZxwADMLsQLsxAMzgBG` |
| 261 | Rogue | Subtlety | Trickster | 10 | 84 | 12% | 54 | `CUQAAAAAAAAAAAAAAAAAAAAAAAgx2MAAAAAwsMGLTMbLjxMjZgZmZGzMbzYGbbzMzMzMjBjZ2GAAAAGMGwYWMMwAzCL0iNMDYmBzYA` |
| 262 | Shaman | Elemental | Farseer | 10 | 123 | 8% | 106 | `CYQAAAAAAAAAAAAAAAAAAAAAAAAAAAzMbLzMmZmZZbZMMjBAAAAsYmNYADY2YCMLAwsMzMjx2iJMzsMWmZmZMsMLzYxMDzsMAgBAmZMMMA` |
| 263 | Shaman | Enhancement | Stormbringer | 5 | 48 | 10% | 38 | `CcQAAAAAAAAAAAAAAAAAAAAAAMzMzgZmZmZmhZmZAAAAAAAAA2AsZGDbwCMDDNYBgZZGzMjllZgZmNWmZmZYYMDAwMMmZMzEYmBDGDA` |
| 264 | Shaman | Restoration | Totemic | 12 | 115 | 10% | 92 | `CgQAAAAAAAAAAAAAAAAAAAAAAAAAAgBAAAAzMzsssNjZGjZGzMDjFYDmxiGbDgZgNzwMYbMmpZbZmZzMmFWMPwMjZYWGAAAYmZwMDAMYG` |
| 265 | Warlock | Affliction | Soul Harvester | 9 | 33 | 27% | 24 | `CkQAAAAAAAAAAAAAAAAAAAAAAwMzMzoZhhZmZmlBAAYmZZ2mZmlxAAjllBGwAmhtADbDAAAzAAAYmhZmxgZYmZmZGDmZmZAAzAD` |
| 266 | Warlock | Demonology | Diabolist | 10 | 126 | 8% | 99 | `CoQAAAAAAAAAAAAAAAAAAAAAAYmhZGNbmx2MzYWGAAAAAAAwYGDLwAbDb0wixMjlZbmZGzAAzMGzMzMAzMDzsBAAGzMzYYYZGDYA` |
| 267 | Warlock | Destruction | Hellcaller | 2 | 58 | 3% | 57 | `CsQAAAAAAAAAAAAAAAAAAAAAAwMmZGNLMzmZmZWmFzMzsYMWMDAAmZGzMziNYgZxoxMAmNsxAAAjBGbAAzMYMjZsBAAYmZGAAGDD` |
| 269 | Monk | Windwalker | Shado-Pan | 2 | 60 | 3% | 55 | `C0QAAAAAAAAAAAAAAAAAAAAAAMzYM2GmhlZGbzAAAAAAAAAAAAsMMCzwwAmZGmZmZY2GmhZZmAAWMz2MjZmZmBAwGAMLzSzMzsAgBmZAYsMAGwFA` |
| 270 | Monk | Mistweaver | Conduit of the Celestials | 5 | 41 | 12% | 35 | `C4QAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAghFbjlhNLGzMLLzYDjZYmlltZGLMjmxMgBDGjZmZGmtxYwiJAAAAAAYxyssMbzMAAwAGgZAjhxiMmBA` |
| 577 | DemonHunter | Havoc | Aldrachi Reaver | 15 | 89 | 17% | 60 | `CEkAAAAAAAAAAAAAAAAAAAAAAYgZmZ2MmZmxMzkxMDAAAAAAYWegxsNDzMz2MzYZmxMWmZYmlZ2mBDjlNmwYmxwCAAAAAAAYmBYAAAAYA` |
| 1467 | Evoker | Devastation | Scalecommander | 5 | 32 | 16% | 26 | `CsbBAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAjZwMDzwMgBjZaMzMNzM2mZmZmZmZmZGwMmZGzMLzMDMwYwGsMGN2GAzAwGGYmBz4BA` |
| 1468 | Evoker | Preservation | Flameshaper | 4 | 33 | 12% | 27 | `CwbBAAAAAAAAAAAAAAAAAAAAAAAAAAAmZmZ2WmZGDjxsZGw2wAAAzYmZmZMMTMmBAAAMzMTGzMzMGzAAjZgFwGYGmAbM2MMDwMDD` |
| 1473 | Evoker | Augmentation | Chronowarden | 1 | 8 | 12% | 8 | `CEcBAAAAAAAAAAAAAAAAAAAAAMmZmZbmZmZWGYmlZYmxMAAAAAAAAwM8AzYGjpGzMzAAAAAzMjxMzyYmBmhBGzYhFYgZYoBWgZmZGAYA` |
| 1480 | DemonHunter | Devourer | Annihilator | 7 | 50 | 14% | 38 | `CgcBAAAAAAAAAAAAAAAAAAAAAAA2mxMzMzYmxwMAAAAAAALGz2gZAAAAAAAAYGzwMzMzMzMzMMziZMWkFmZmZ2abmZGADDAAPwYGGzA` |
